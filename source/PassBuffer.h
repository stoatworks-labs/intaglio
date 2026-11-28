#pragma once

#include <FFGLSDK.h>

namespace intaglio
{
/**
    An off-screen buffer for one stage of the chain.

    Four things on top of the SDK's FFGLFBO.

    **It reallocates only when it has to.** Ensure() is called every frame and
    is a no-op in the overwhelming majority of them. The phase buffer is sized
    from the ruling, so it changes size whenever Line Pitch moves it to a new
    divisor, which an operator may well be dragging, so this path has to be
    cheap.

    **It actually frees its colour texture.** `ffglex::FFGLFBO::Release()`
    deletes the framebuffer and the depth renderbuffer, then tests
    `depthBufferID` a second time where it plainly meant `colorTextureID` --
    so the colour texture is leaked on every release (SDK b1afaf9,
    `FFGLFBO.cpp`). `Destroy()` deletes it first.

    **It owns its filtering**, because this plugin's buffers want two
    different answers (the third sampling, Nearest, comes with the class from
    the rest of the fleet, and no buffer here uses it):

    - the copy, phase and ink buffers are bilinear (`GL_LINEAR`). For the
      phase buffer that is load-bearing: it is a reduced buffer, three or four
      texels a pitch, and the engrave pass reads it at picture size, so the
      filter is what turns those texels back into a smooth hatch coordinate;
    - the tone buffer needs a full mip chain, because Detail reads the tone at
      a level rather than at a pixel (a wide Sobel over an un-reduced texture
      is an aliased fine gradient, not a coarse one). The two tensor buffers
      carry one too, for the blur: past kMaxTaps texels of reach its taps
      read a coarser level (tensorBlurFor in Intaglio.cpp). Every other
      reader of the tensor asks for level 0 by name.

    **It has no depth buffer.** `FFGLFBO::Initialise()` always attaches a
    24-bit depth renderbuffer the size of the picture, and nothing here draws
    with depth: at 4K that is about 32 MB a buffer for nothing. Ensure()
    allocates through InitialiseColourOnly() instead, the same steps with the
    colour texture alone.
*/
class PassBuffer : public ffglex::FFGLFBO
{
public:
	enum class Sampling
	{
		Nearest,  ///< for data read texel-for-texel. No filtering, no mip chain.
		Linear,   ///< for pictures read between texels. Bilinear, no mip chain.
		Mipmapped ///< for pictures that also get reduced. Trilinear + GenerateMipmaps().
	};

	~PassBuffer();

	/// Allocate at this size and format, reusing the existing buffer if it
	/// already matches. Newly allocated buffers are cleared, so nothing ever
	/// reads whatever texture memory the driver handed back.
	///
	/// It binds the texture on whichever unit is active and leaves 0 bound
	/// there (an ffglex scoped binding), so the caller chooses the unit:
	/// HostGLState in Intaglio.cpp makes it unit 0, never the host's.
	bool Ensure( GLsizei requestedWidth, GLsizei requestedHeight, GLint format, Sampling sampling );

	/// Rebuild the mip chain from level 0. Call after rendering into a
	/// Sampling::Mipmapped buffer and before anything samples it; a stale chain
	/// does not look like an error, it looks like the wrong footage. Binds on
	/// the active unit, as Ensure() does.
	void GenerateMipmaps();

	/// Highest mip level this buffer has, i.e. the 1x1 one. The tensor pass
	/// needs it as a uniform, to hold Detail's level to the chain that exists:
	/// `textureQueryLevels` is GLSL 4.30 and these shaders are 4.10.
	float MaxMipLevel() const;

	/// Clear to transparent black. Ensure() calls it on every new allocation;
	/// nothing else does, because nothing here keeps a history (the plate is a
	/// pure function of the frame). It leaves the clear colour at transparent
	/// black, which is why HostGLState saves and restores the host's.
	void Clear();

	/// The colour texture, for binding as an input to a later pass.
	///
	/// The SDK keeps `colorTextureID` protected and offers only
	/// `GetTextureInfo()`, which builds and returns an `FFGLTextureStruct` --
	/// six fields assembled to reach one of them, at every bind of every pass
	/// of every frame. A subclass can just say which texture it is.
	GLuint TextureID() const
	{
		return colorTextureID;
	}

	/// Release everything, including the colour texture the SDK forgets.
	void Destroy();

	bool IsValid() const
	{
		return GetGLID() != 0;
	}

private:
	/// FFGLFBO::Initialise() less the depth renderbuffer: the framebuffer, the
	/// colour texture and its attachment, and everything released again if
	/// the framebuffer is not complete.
	bool InitialiseColourOnly( GLsizei requestedWidth, GLsizei requestedHeight, GLint format );

	Sampling sampling = Sampling::Nearest;
};

} // namespace intaglio
