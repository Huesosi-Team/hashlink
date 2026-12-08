#define HL_NAME(n) opus_##n
#include <hl.h>
#include <opusfile.h>

typedef struct {
	void (*finalize)( void * );
	OggOpusFile *file;
	int channels;
	int samples;
} opus_file;

static void file_finalize( opus_file *o ) {
	if( o->file ) {
		op_free(o->file);
		o->file = NULL;
	}
}

HL_PRIM opus_file *HL_NAME(file_open)( vbyte *bytes, int size ) {
	OggOpusFile *f;
	opus_file *o;
	ogg_int64_t total;
	int links, i, stereo = 0;
	hl_blocking(true);
	f = op_open_memory((const unsigned char*)bytes, (size_t)size, NULL);
	hl_blocking(false);
	if( f == NULL ) return NULL;
	total = op_pcm_total(f, -1);
	links = op_link_count(f);
	if( total < 0 || links <= 0 ) {
		op_free(f);
		return NULL;
	}
	for( i = 0; i < links; i++ ) {
		const OpusHead *head = op_head(f, i);
		if( head == NULL ) {
			op_free(f);
			return NULL;
		}
		if( head->channel_count != 1 ) stereo = 1;
	}
	o = (opus_file*)hl_gc_alloc_finalizer(sizeof(opus_file));
	o->finalize = (void(*)(void*))file_finalize;
	o->file = f;
	o->channels = stereo ? 2 : 1;
	o->samples = total > 0x7FFFFFFF ? 0x7FFFFFFF : (int)total;
	return o;
}

HL_PRIM void HL_NAME(file_info)( opus_file *o, int *channels, int *samples ) {
	*channels = o->channels;
	*samples = o->samples;
}

HL_PRIM bool HL_NAME(file_seek)( opus_file *o, int sample ) {
	int r;
	if( o->file == NULL || sample < 0 ) return false;
	hl_blocking(true);
	r = op_pcm_seek(o->file, sample);
	hl_blocking(false);
	return r == 0;
}

HL_PRIM int HL_NAME(file_read)( opus_file *o, vbyte *output, int size ) {
	opus_int16 *pcm = (opus_int16*)output;
	int wanted = size / (o->channels * 2);
	int done = 0;
	int err = 0;
	if( o->file == NULL ) return -1;
	hl_blocking(true);
	while( done < wanted ) {
		int r;
		if( o->channels == 2 )
			r = op_read_stereo(o->file, pcm + done * 2, (wanted - done) * 2);
		else
			r = op_read(o->file, pcm + done, wanted - done, NULL);
		if( r == OP_HOLE ) continue;
		if( r < 0 ) {
			err = 1;
			break;
		}
		if( r == 0 ) break;
		done += r;
	}
	hl_blocking(false);
	if( done == 0 && err ) return -1;
	return done * o->channels * 2;
}

HL_PRIM void HL_NAME(file_close)( opus_file *o ) {
	file_finalize(o);
}

HL_PRIM vbyte *HL_NAME(version)() {
	return (vbyte*)opus_get_version_string();
}

#define _OPUS_FILE _ABSTRACT(opus_file)

DEFINE_PRIM(_OPUS_FILE, file_open, _BYTES _I32);
DEFINE_PRIM(_VOID, file_info, _OPUS_FILE _REF(_I32) _REF(_I32));
DEFINE_PRIM(_BOOL, file_seek, _OPUS_FILE _I32);
DEFINE_PRIM(_I32, file_read, _OPUS_FILE _BYTES _I32);
DEFINE_PRIM(_VOID, file_close, _OPUS_FILE);
DEFINE_PRIM(_BYTES, version, _NO_ARG);
