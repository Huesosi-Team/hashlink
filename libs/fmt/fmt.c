#define HL_NAME(n) fmt_##n
#include <hl.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <zlib.h>

#define __SDL_SOUND_INTERNAL__
#include <SDL3_sound/SDL_sound.h>
#include <SDL_sound_internal.h>

/* ------------------------------------------------- IMG --------------------------------------------------- */

typedef struct {
	unsigned char a,r,g,b;
} pixel;

static SDL_PixelFormat fmt_to_sdl_pixel_format(int format, int *bpp) 
{
	switch (format) 
	{
		case 0:  *bpp = 3; return SDL_PIXELFORMAT_RGB24;
		case 1:  *bpp = 3; return SDL_PIXELFORMAT_BGR24;
		case 2:  *bpp = 4; return SDL_PIXELFORMAT_RGBX32;
		case 3:  *bpp = 4; return SDL_PIXELFORMAT_BGRX32;
		case 4:  *bpp = 4; return SDL_PIXELFORMAT_XBGR32;
		case 5:  *bpp = 4; return SDL_PIXELFORMAT_XRGB32;
		case 6:
		case 12: *bpp = 1; return SDL_PIXELFORMAT_INDEX8;
		case 7:  *bpp = 4; return SDL_PIXELFORMAT_RGBA32;
		case 8:  *bpp = 4; return SDL_PIXELFORMAT_BGRA32;
		case 9:  *bpp = 4; return SDL_PIXELFORMAT_ABGR32;
		case 10: *bpp = 4; return SDL_PIXELFORMAT_ARGB32;
		default: *bpp = 0; return SDL_PIXELFORMAT_UNKNOWN;
	}
}

HL_PRIM bool HL_NAME(img_info)( vbyte *data, int dataLen, int *width, int *height ) 
{
	hl_blocking(true);
	SDL_IOStream *io = SDL_IOFromConstMem(data, (size_t)dataLen);
	if (!io) 
	{
		hl_blocking(false);
		return false;
	}

	SDL_Surface *surf = IMG_Load_IO(io, true);

	if (!surf) 
	{
		hl_blocking(false);
		return false;
	}
	*width = surf->w;
	*height = surf->h;
	SDL_DestroySurface(surf);
	hl_blocking(false);
	return true;
}

HL_PRIM bool HL_NAME(img_decode)( vbyte *data, int dataLen, vbyte *out, int width, int height, int stride, int format, int flags ) 
{
	int bpp = 0;
	SDL_PixelFormat targetFmt = fmt_to_sdl_pixel_format(format, &bpp);
	if (targetFmt == SDL_PIXELFORMAT_UNKNOWN || bpp == 0) 
	{
		hl_error("Unsupported format %d", format);
		return false;
	}

	hl_blocking(true);

	SDL_IOStream *io = SDL_IOFromConstMem(data, (size_t)dataLen);
	if (!io) 
	{
		hl_blocking(false);
		return false;
	}

	SDL_Surface *surf = IMG_Load_IO(io, true);
	if (!surf) 
	{
		hl_blocking(false);
		return false;
	}

	if (surf->w != width || surf->h != height) 
	{
		SDL_DestroySurface(surf);
		hl_blocking(false);
		return false;
	}

	if (surf->format != targetFmt) 
	{
		SDL_Surface *converted = SDL_ConvertSurface(surf, targetFmt);
		SDL_DestroySurface(surf);
		if (!converted) 
		{
			hl_blocking(false);
			return false;
		}
		surf = converted;
	}

	const int rowBytes = width * bpp;
	const bool bottomUp = (flags & 1) != 0;
	const uint8_t *src = (const uint8_t *)surf->pixels;

	for (int y = 0; y < height; y++) 
	{
		int dstY = bottomUp ? (height - 1 - y) : y;
		memcpy(out + dstY * stride, src + y * surf->pitch, rowBytes);
	}

	SDL_DestroySurface(surf);
	hl_blocking(false);
	return true;
}

HL_PRIM void HL_NAME(img_scale)( vbyte *out, int outPos, int outStride, int outWidth, int outHeight, vbyte *in, int inPos, int inStride, int inWidth, int inHeight, int flags ) 
{
	int x, y;

	float scaleX = outWidth <= 1 ? 0.0f : (float)((inWidth - 1.001f) / (outWidth - 1));
	float scaleY = outHeight <= 1 ? 0.0f : (float)((inHeight - 1.001f) / (outHeight - 1));
	out += outPos;
	in += inPos;

	hl_blocking(true);

	for(y=0; y<outHeight; y++) 
	{
		for(x=0; x<outWidth; x++) 
		{
			float fx = x * scaleX;
			float fy = y * scaleY;

			int ix = (int)fx;
			int iy = (int)fy;
			if( (flags & 1) == 0 ) {
				// nearest
				vbyte *rin = in + iy * inStride;
				*(pixel*)out = *(pixel*)(rin + (ix<<2));
				out += 4;
			} else {
				// bilinear
				float rx = fx - ix;
				float ry = fy - iy;
				float rx1 = 1.0f - rx;
				float ry1 = 1.0f - ry;
				int w1 = (int)(rx1 * ry1 * 256.0f);
				int w2 = (int)(rx * ry1 * 256.0f);
				int w3 = (int)(rx1 * ry * 256.0f);
				int w4 = (int)(rx * ry * 256.0f);
				vbyte *rin = in + iy * inStride;
				pixel p1 = *(pixel*)(rin + (ix<<2));
				pixel p2 = *(pixel*)(rin + ((ix + 1)<<2));
				pixel p3 = *(pixel*)(rin + inStride + (ix<<2));
				pixel p4 = *(pixel*)(rin + inStride + ((ix + 1)<<2));
				*out++ = (unsigned char)((p1.a * w1 + p2.a * w2 + p3.a * w3 + p4.a * w4 + 128)>>8);
				*out++ = (unsigned char)((p1.r * w1 + p2.r * w2 + p3.r * w3 + p4.r * w4 + 128)>>8);
				*out++ = (unsigned char)((p1.g * w1 + p2.g * w2 + p3.g * w3 + p4.g * w4 + 128)>>8);
				*out++ = (unsigned char)((p1.b * w1 + p2.b * w2 + p3.b * w3 + p4.b * w4 + 128)>>8);
			}
		}
		out += outStride - (outWidth << 2);
	}
	hl_blocking(false);
}

DEFINE_PRIM(_BOOL, img_info, _BYTES _I32 _REF(_I32) _REF(_I32));
DEFINE_PRIM(_BOOL, img_decode, _BYTES _I32 _BYTES _I32 _I32 _I32 _I32 _I32);
DEFINE_PRIM(_VOID, img_scale, _BYTES _I32 _I32 _I32 _I32 _BYTES _I32 _I32 _I32 _I32 _I32);

/* ------------------------------------------------- ZLIB --------------------------------------------------- */

typedef struct _fmt_zip fmt_zip;
struct _fmt_zip {
	void (*finalize)( fmt_zip * );
	z_stream *z;
	int flush;
	bool inflate;
};

static void free_stream_inf( fmt_zip *v ) {
	if( v->inflate )
		inflateEnd(v->z); // no error
	else
		deflateEnd(v->z);
	free(v->z);
	v->z = NULL;
	v->finalize = NULL;
}

static void zlib_error( z_stream *z, int err ) {
	hl_buffer *b = hl_alloc_buffer();
	vdynamic *d;
	hl_buffer_cstr(b, "ZLib Error : ");
	if( z && z->msg ) {
		hl_buffer_cstr(b,z->msg);
		hl_buffer_cstr(b," (");
	}
	d = hl_alloc_dynamic(&hlt_i32);
	d->v.i = err;
	hl_buffer_val(b,d);
	if( z && z->msg )
		hl_buffer_char(b,')');
	d = hl_alloc_dynamic(&hlt_bytes);
	d->v.ptr = hl_buffer_content(b,NULL);
	hl_throw(d);
}

HL_PRIM fmt_zip *HL_NAME(inflate_init)( int wbits ) {
	z_stream *z;
	int err;
	fmt_zip *s;
	if( wbits == 0 )
		wbits = MAX_WBITS;
	z = (z_stream*)malloc(sizeof(z_stream));
	memset(z,0,sizeof(z_stream));
	if( (err = inflateInit2(z,wbits)) != Z_OK ) {
		free(z);
		zlib_error(NULL,err);
	}
	s = (fmt_zip*)hl_gc_alloc_finalizer(sizeof(fmt_zip));
	s->finalize = free_stream_inf;
	s->flush = Z_NO_FLUSH;
	s->z = z;
	s->inflate = true;
	return s;
}

HL_PRIM fmt_zip *HL_NAME(deflate_init)( int level ) {
	z_stream *z;
	int err;
	fmt_zip *s;
	z = (z_stream*)malloc(sizeof(z_stream));
	memset(z,0,sizeof(z_stream));
	if( (err = deflateInit(z,level)) != Z_OK ) {
		free(z);
		zlib_error(NULL,err);
	}
	s = (fmt_zip*)hl_gc_alloc_finalizer(sizeof(fmt_zip));
	s->finalize = free_stream_inf;
	s->flush = Z_NO_FLUSH;
	s->z = z;
	s->inflate = false;
	return s;
}

HL_PRIM void HL_NAME(zip_end)( fmt_zip *z ) {
	free_stream_inf(z);
}

HL_PRIM void HL_NAME(zip_flush_mode)( fmt_zip *z, int flush ) {
	switch( flush ) {
	case 0:
		z->flush = Z_NO_FLUSH;
		break;
	case 1:
		z->flush = Z_SYNC_FLUSH;
		break;
	case 2:
		z->flush = Z_FULL_FLUSH;
		break;
	case 3:
		z->flush = Z_FINISH;
		break;
	case 4:
		z->flush = Z_BLOCK;
		break;
	default:
		hl_error("Invalid flush mode %d",flush);
		break;
	}
}

HL_PRIM bool HL_NAME(inflate_buffer)( fmt_zip *zip, vbyte *src, int srcpos, int srclen, vbyte *dst, int dstpos, int dstlen, int *read, int *write ) {
	int slen, dlen, err;
	z_stream *z = zip->z;
	slen = srclen - srcpos;
	dlen = dstlen - dstpos;
	if( srcpos < 0 || dstpos < 0 || slen < 0 || dlen < 0 )
		hl_error("Out of range");
	hl_blocking(true);
	z->next_in = (Bytef*)(src + srcpos);
	z->next_out = (Bytef*)(dst + dstpos);
	z->avail_in = slen;
	z->avail_out = dlen;
	if( (err = inflate(z,zip->flush)) < 0 ) {
		hl_blocking(false);
		zlib_error(z,err);
	}
	z->next_in = NULL;
	z->next_out = NULL;
	*read = slen - z->avail_in;
	*write = dlen - z->avail_out;
	hl_blocking(false);
	return err == Z_STREAM_END;
}

HL_PRIM bool HL_NAME(deflate_buffer)( fmt_zip *zip, vbyte *src, int srcpos, int srclen, vbyte *dst, int dstpos, int dstlen, int *read, int *write ) {
	int slen, dlen, err;
	z_stream *z = zip->z;
	slen = srclen - srcpos;
	dlen = dstlen - dstpos;
	if( srcpos < 0 || dstpos < 0 || slen < 0 || dlen < 0 )
		hl_error("Out of range");
	hl_blocking(true);
	z->next_in = (Bytef*)(src + srcpos);
	z->next_out = (Bytef*)(dst + dstpos);
	z->avail_in = slen;
	z->avail_out = dlen;
	if( (err = deflate(z,zip->flush)) < 0 ) {
		hl_blocking(false);
		zlib_error(z,err);
	}
	z->next_in = NULL;
	z->next_out = NULL;
	*read = slen - z->avail_in;
	*write = dlen - z->avail_out;
	hl_blocking(false);
	return err == Z_STREAM_END;
}

HL_PRIM int HL_NAME(deflate_bound)( fmt_zip *zip, int size ) {
	return deflateBound(zip->z,size);
}

#define _ZIP _ABSTRACT(fmt_zip)

DEFINE_PRIM(_ZIP, inflate_init, _I32);
DEFINE_PRIM(_ZIP, deflate_init, _I32);
DEFINE_PRIM(_I32, deflate_bound, _ZIP _I32);
DEFINE_PRIM(_VOID, zip_end, _ZIP);
DEFINE_PRIM(_VOID, zip_flush_mode, _ZIP _I32);
DEFINE_PRIM(_BOOL, inflate_buffer, _ZIP _BYTES _I32 _I32 _BYTES _I32 _I32 _REF(_I32) _REF(_I32));
DEFINE_PRIM(_BOOL, deflate_buffer, _ZIP _BYTES _I32 _I32 _BYTES _I32 _I32 _REF(_I32) _REF(_I32));

/* ----------------------------------------------- SOUND ------------------------------------------------ */

typedef struct _fmt_snd fmt_snd;
struct _fmt_snd {
	void (*finalize)( fmt_snd * );
	Sound_Sample *sample;
	Uint8 *pending;
	int pendingBytes;
	int frameBytes;
	int channels;
	int rate;
	int frames;
	SDL_AudioFormat format;
};

static bool snd_initialized = false;

static void snd_finalize( fmt_snd *o ) {
	if( o->sample ) Sound_FreeSample(o->sample);
	o->sample = NULL;
}

static void snd_convert( SDL_AudioFormat format, const Uint8 *src, short *dst, int count ) {
	int i;
	bool swap = SDL_AUDIO_ISBIGENDIAN(format) != 0;
	switch( SDL_AUDIO_BITSIZE(format) ) {
	case 8:
		if( SDL_AUDIO_ISSIGNED(format) )
			for( i = 0; i < count; i++ ) dst[i] = (short)(((Sint8)src[i]) << 8);
		else
			for( i = 0; i < count; i++ ) dst[i] = (short)((((int)src[i]) - 128) << 8);
		break;
	case 16:
		if( swap )
			for( i = 0; i < count; i++ ) dst[i] = (short)SDL_Swap16(((const Uint16*)src)[i]);
		else
			memcpy(dst, src, count * 2);
		break;
	case 32:
		if( SDL_AUDIO_ISFLOAT(format) ) {
			for( i = 0; i < count; i++ ) {
				Uint32 bits = ((const Uint32*)src)[i];
				float f;
				int v;
				if( swap ) bits = SDL_Swap32(bits);
				memcpy(&f, &bits, 4);
				f *= 32768.f;
				v = (int)(f >= 0 ? f + 0.5f : f - 0.5f);
				if( v > 32767 ) v = 32767;
				if( v < -32768 ) v = -32768;
				dst[i] = (short)v;
			}
		} else {
			for( i = 0; i < count; i++ ) {
				Uint32 bits = ((const Uint32*)src)[i];
				if( swap ) bits = SDL_Swap32(bits);
				dst[i] = (short)(((Sint32)bits) >> 16);
			}
		}
		break;
	default:
		memset(dst, 0, count * 2);
		break;
	}
}

static bool snd_fill( fmt_snd *o ) {
	Uint32 br;
	if( o->pendingBytes >= o->frameBytes ) return true;
	o->pendingBytes = 0;
	while( true ) {
		if( o->sample->flags & (SOUND_SAMPLEFLAG_EOF | SOUND_SAMPLEFLAG_ERROR) ) return false;
		br = Sound_Decode(o->sample);
		if( br >= (Uint32)o->frameBytes ) break;
		if( br == 0 && !(o->sample->flags & SOUND_SAMPLEFLAG_EAGAIN) ) return false;
	}
	o->pending = (Uint8*)o->sample->buffer;
	o->pendingBytes = (int)br - ((int)br % o->frameBytes);
	return true;
}

static int snd_skip( fmt_snd *o, Sint64 frames ) {
	while( frames > 0 ) {
		int avail;
		if( !snd_fill(o) ) return 0;
		avail = o->pendingBytes / o->frameBytes;
		if( avail > frames ) avail = (int)frames;
		o->pending += avail * o->frameBytes;
		o->pendingBytes -= avail * o->frameBytes;
		frames -= avail;
	}
	return 1;
}

static Sint64 snd_count_frames( fmt_snd *o ) {
	Sint64 total = 0;
	while( snd_fill(o) ) {
		total += o->pendingBytes / o->frameBytes;
		o->pendingBytes = 0;
	}
	o->pendingBytes = 0;
	Sound_Rewind(o->sample);
	return total;
}

HL_PRIM fmt_snd *HL_NAME(snd_open)( vbyte *bytes, int size, vbyte *ext ) {
	fmt_snd *o;
	Sound_Sample *sample;
	Sound_SampleInternal *internal;
	Sint64 frames;
	if( !snd_initialized ) {
		if( !Sound_Init() ) return NULL;
		snd_initialized = true;
	}
	hl_blocking(true);
	sample = Sound_NewSampleFromMem((const Uint8*)bytes, (Uint32)size, (const char*)ext, NULL, 16384);
	hl_blocking(false);
	if( sample == NULL ) return NULL;
	o = (fmt_snd*)hl_gc_alloc_finalizer(sizeof(fmt_snd));
	memset(o, 0, sizeof(fmt_snd));
	o->finalize = snd_finalize;
	o->sample = sample;
	o->format = sample->actual.format;
	o->channels = sample->actual.channels;
	o->rate = sample->actual.freq;
	o->frameBytes = SDL_AUDIO_BYTESIZE(o->format) * o->channels;
	if( o->frameBytes <= 0 || o->rate <= 0 ) {
		snd_finalize(o);
		return NULL;
	}
	internal = (Sound_SampleInternal*)sample->opaque;
	if( internal->total_frames > 0 )
		frames = (Sint64)internal->total_frames;
	else if( internal->total_time >= 0 )
		frames = ((Sint64)internal->total_time * o->rate) / 1000;
	else {
		hl_blocking(true);
		frames = snd_count_frames(o);
		hl_blocking(false);
	}
	if( frames > 0x7FFFFFFF ) frames = 0x7FFFFFFF;
	o->frames = (int)frames;
	return o;
}

HL_PRIM void HL_NAME(snd_info)( fmt_snd *o, int *channels, int *rate, int *frames ) {
	*channels = o->channels;
	*rate = o->rate;
	*frames = o->frames;
}

HL_PRIM bool HL_NAME(snd_seek)( fmt_snd *o, int frame ) {
	Sint64 landed = 0;
	bool ok = false;
	Uint32 ms;
	int tries;
	if( frame < 0 ) return false;
	o->pendingBytes = 0;
	hl_blocking(true);
	if( frame == 0 || !(o->sample->flags & SOUND_SAMPLEFLAG_CANSEEK) ) {
		ok = Sound_Rewind(o->sample) != 0;
		landed = 0;
	} else {
		ms = (Uint32)(((Uint64)frame * 1000) / (Uint64)o->rate);
		for( tries = 0; tries < 4; tries++ ) {
			ok = Sound_Seek(o->sample, ms) != 0;
			if( !ok ) break;
			landed = (Sint64)(Uint32)(((float)o->rate / 1000.0f) * (float)ms);
			if( landed <= frame || ms == 0 ) break;
			ms--;
		}
		if( ok && landed > frame ) {
			ok = Sound_Rewind(o->sample) != 0;
			landed = 0;
		}
	}
	if( ok ) ok = snd_skip(o, (Sint64)frame - landed) != 0;
	hl_blocking(false);
	return ok;
}

HL_PRIM int HL_NAME(snd_read)( fmt_snd *o, vbyte *output, int size ) {
	int outFrame = o->channels * 2;
	int wanted = size / outFrame;
	int done = 0;
	hl_blocking(true);
	while( done < wanted ) {
		int avail;
		if( !snd_fill(o) ) break;
		avail = o->pendingBytes / o->frameBytes;
		if( avail > wanted - done ) avail = wanted - done;
		snd_convert(o->format, o->pending, (short*)(output + done * outFrame), avail * o->channels);
		o->pending += avail * o->frameBytes;
		o->pendingBytes -= avail * o->frameBytes;
		done += avail;
	}
	hl_blocking(false);
	if( done == 0 && (o->sample->flags & SOUND_SAMPLEFLAG_ERROR) ) return -1;
	return done * outFrame;
}

#define _SND _ABSTRACT(fmt_snd)

DEFINE_PRIM(_SND, snd_open, _BYTES _I32 _BYTES);
DEFINE_PRIM(_VOID, snd_info, _SND _REF(_I32) _REF(_I32) _REF(_I32));
DEFINE_PRIM(_BOOL, snd_seek, _SND _I32);
DEFINE_PRIM(_I32, snd_read, _SND _BYTES _I32);

/* ------------------------------------------------- CRYPTO --------------------------------------------------- */

typedef unsigned int uint32;
typedef unsigned char uint8;

typedef struct {
    uint32 total[2];
    uint32 state[4];
    uint8 buffer[64];
} md5_context;

#define GET_UINT32(n,b,i)                       \
{                                               \
    (n) = ( (uint32) (b)[(i)    ]       )       \
        | ( (uint32) (b)[(i) + 1] <<  8 )       \
        | ( (uint32) (b)[(i) + 2] << 16 )       \
        | ( (uint32) (b)[(i) + 3] << 24 );      \
}

#define PUT_UINT32(n,b,i)                       \
{                                               \
    (b)[(i)    ] = (uint8) ( (n)       );       \
    (b)[(i) + 1] = (uint8) ( (n) >>  8 );       \
    (b)[(i) + 2] = (uint8) ( (n) >> 16 );       \
    (b)[(i) + 3] = (uint8) ( (n) >> 24 );       \
}

static void md5_starts( md5_context *ctx ) {
    ctx->total[0] = 0;
    ctx->total[1] = 0;
    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xEFCDAB89;
    ctx->state[2] = 0x98BADCFE;
    ctx->state[3] = 0x10325476;
}

static void md5_process( md5_context *ctx, uint8 data[64] ) {
    uint32 X[16], A, B, C, D;
    GET_UINT32( X[0],  data,  0 );
    GET_UINT32( X[1],  data,  4 );
    GET_UINT32( X[2],  data,  8 );
    GET_UINT32( X[3],  data, 12 );
    GET_UINT32( X[4],  data, 16 );
    GET_UINT32( X[5],  data, 20 );
    GET_UINT32( X[6],  data, 24 );
    GET_UINT32( X[7],  data, 28 );
    GET_UINT32( X[8],  data, 32 );
    GET_UINT32( X[9],  data, 36 );
    GET_UINT32( X[10], data, 40 );
    GET_UINT32( X[11], data, 44 );
    GET_UINT32( X[12], data, 48 );
    GET_UINT32( X[13], data, 52 );
    GET_UINT32( X[14], data, 56 );
    GET_UINT32( X[15], data, 60 );

#define S(x,n) ((x << n) | ((x & 0xFFFFFFFF) >> (32 - n)))

#define P(a,b,c,d,k,s,t)                                \
{                                                       \
    a += F(b,c,d) + X[k] + t; a = S(a,s) + b;           \
}

    A = ctx->state[0];
    B = ctx->state[1];
    C = ctx->state[2];
    D = ctx->state[3];

#define F(x,y,z) (z ^ (x & (y ^ z)))

    P( A, B, C, D,  0,  7, 0xD76AA478 );
    P( D, A, B, C,  1, 12, 0xE8C7B756 );
    P( C, D, A, B,  2, 17, 0x242070DB );
    P( B, C, D, A,  3, 22, 0xC1BDCEEE );
    P( A, B, C, D,  4,  7, 0xF57C0FAF );
    P( D, A, B, C,  5, 12, 0x4787C62A );
    P( C, D, A, B,  6, 17, 0xA8304613 );
    P( B, C, D, A,  7, 22, 0xFD469501 );
    P( A, B, C, D,  8,  7, 0x698098D8 );
    P( D, A, B, C,  9, 12, 0x8B44F7AF );
    P( C, D, A, B, 10, 17, 0xFFFF5BB1 );
    P( B, C, D, A, 11, 22, 0x895CD7BE );
    P( A, B, C, D, 12,  7, 0x6B901122 );
    P( D, A, B, C, 13, 12, 0xFD987193 );
    P( C, D, A, B, 14, 17, 0xA679438E );
    P( B, C, D, A, 15, 22, 0x49B40821 );

#undef F

#define F(x,y,z) (y ^ (z & (x ^ y)))

    P( A, B, C, D,  1,  5, 0xF61E2562 );
    P( D, A, B, C,  6,  9, 0xC040B340 );
    P( C, D, A, B, 11, 14, 0x265E5A51 );
    P( B, C, D, A,  0, 20, 0xE9B6C7AA );
    P( A, B, C, D,  5,  5, 0xD62F105D );
    P( D, A, B, C, 10,  9, 0x02441453 );
    P( C, D, A, B, 15, 14, 0xD8A1E681 );
    P( B, C, D, A,  4, 20, 0xE7D3FBC8 );
    P( A, B, C, D,  9,  5, 0x21E1CDE6 );
    P( D, A, B, C, 14,  9, 0xC33707D6 );
    P( C, D, A, B,  3, 14, 0xF4D50D87 );
    P( B, C, D, A,  8, 20, 0x455A14ED );
    P( A, B, C, D, 13,  5, 0xA9E3E905 );
    P( D, A, B, C,  2,  9, 0xFCEFA3F8 );
    P( C, D, A, B,  7, 14, 0x676F02D9 );
    P( B, C, D, A, 12, 20, 0x8D2A4C8A );

#undef F

#define F(x,y,z) (x ^ y ^ z)

    P( A, B, C, D,  5,  4, 0xFFFA3942 );
    P( D, A, B, C,  8, 11, 0x8771F681 );
    P( C, D, A, B, 11, 16, 0x6D9D6122 );
    P( B, C, D, A, 14, 23, 0xFDE5380C );
    P( A, B, C, D,  1,  4, 0xA4BEEA44 );
    P( D, A, B, C,  4, 11, 0x4BDECFA9 );
    P( C, D, A, B,  7, 16, 0xF6BB4B60 );
    P( B, C, D, A, 10, 23, 0xBEBFBC70 );
    P( A, B, C, D, 13,  4, 0x289B7EC6 );
    P( D, A, B, C,  0, 11, 0xEAA127FA );
    P( C, D, A, B,  3, 16, 0xD4EF3085 );
    P( B, C, D, A,  6, 23, 0x04881D05 );
    P( A, B, C, D,  9,  4, 0xD9D4D039 );
    P( D, A, B, C, 12, 11, 0xE6DB99E5 );
    P( C, D, A, B, 15, 16, 0x1FA27CF8 );
    P( B, C, D, A,  2, 23, 0xC4AC5665 );

#undef F

#define F(x,y,z) (y ^ (x | ~z))

    P( A, B, C, D,  0,  6, 0xF4292244 );
    P( D, A, B, C,  7, 10, 0x432AFF97 );
    P( C, D, A, B, 14, 15, 0xAB9423A7 );
    P( B, C, D, A,  5, 21, 0xFC93A039 );
    P( A, B, C, D, 12,  6, 0x655B59C3 );
    P( D, A, B, C,  3, 10, 0x8F0CCC92 );
    P( C, D, A, B, 10, 15, 0xFFEFF47D );
    P( B, C, D, A,  1, 21, 0x85845DD1 );
    P( A, B, C, D,  8,  6, 0x6FA87E4F );
    P( D, A, B, C, 15, 10, 0xFE2CE6E0 );
    P( C, D, A, B,  6, 15, 0xA3014314 );
    P( B, C, D, A, 13, 21, 0x4E0811A1 );
    P( A, B, C, D,  4,  6, 0xF7537E82 );
    P( D, A, B, C, 11, 10, 0xBD3AF235 );
    P( C, D, A, B,  2, 15, 0x2AD7D2BB );
    P( B, C, D, A,  9, 21, 0xEB86D391 );

#undef F

    ctx->state[0] += A;
    ctx->state[1] += B;
    ctx->state[2] += C;
    ctx->state[3] += D;
}

static void md5_update( md5_context *ctx, uint8 *input, uint32 length ) {
    uint32 left, fill;
    if( !length )
		return;
    left = ctx->total[0] & 0x3F;
    fill = 64 - left;

    ctx->total[0] += length;
    ctx->total[0] &= 0xFFFFFFFF;

    if( ctx->total[0] < length )
        ctx->total[1]++;

    if( left && length >= fill ) {
        memcpy( (void *) (ctx->buffer + left),
                (void *) input, fill );
        md5_process( ctx, ctx->buffer );
        length -= fill;
        input  += fill;
        left = 0;
    }

    while( length >= 64 ) {
        md5_process( ctx, input );
        length -= 64;
        input  += 64;
    }

    if( length ) {
        memcpy( (void *) (ctx->buffer + left),
                (void *) input, length );
    }
}

static uint8 md5_padding[64] =
{
 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static void md5_finish( md5_context *ctx, uint8 digest[16] ) {
    uint32 last, padn;
    uint32 high, low;
    uint8 msglen[8];

    high = ( ctx->total[0] >> 29 )
         | ( ctx->total[1] <<  3 );
    low  = ( ctx->total[0] <<  3 );

    PUT_UINT32( low,  msglen, 0 );
    PUT_UINT32( high, msglen, 4 );

    last = ctx->total[0] & 0x3F;
    padn = ( last < 56 ) ? ( 56 - last ) : ( 120 - last );

    md5_update( ctx, md5_padding, padn );
    md5_update( ctx, msglen, 8 );

    PUT_UINT32( ctx->state[0], digest,  0 );
    PUT_UINT32( ctx->state[1], digest,  4 );
    PUT_UINT32( ctx->state[2], digest,  8 );
    PUT_UINT32( ctx->state[3], digest, 12 );
}

#include "sha1.h"

HL_PRIM void HL_NAME(digest)( vbyte *out, vbyte *in, int length, int format ) {
	if( format & 256 ) {
		in = (vbyte*)hl_to_utf8((uchar*)in);
		length = (int)strlen((char*)in);
	}
	hl_blocking(true);
	switch( format & 0xFF ) {
	case 0:
		{
			md5_context ctx;
			md5_starts(&ctx);
			md5_update(&ctx,in,(uint32)length);
			md5_finish(&ctx,out);
		}
		break;
	case 1:
		{
			SHA1_CTX ctx;
			sha1_init(&ctx);
			sha1_update(&ctx,in,length);
			sha1_final(&ctx,out);
		}
		break;
	case 2:
		*((int*)out) = crc32(*(int*)out, in, length);
		break;
	case 3:
		*((int*)out) = adler32(*(int*)out, in, length);
		break;
	default:
		hl_blocking(false);
		hl_error("Unknown digest format %d",format&0xFF);
		break;
	}
	hl_blocking(false);
}

DEFINE_PRIM(_VOID, digest, _BYTES _BYTES _I32 _I32);