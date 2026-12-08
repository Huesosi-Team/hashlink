package opus;

private typedef OpusFilePtr = hl.Abstract<"opus_file">;

class OpusFile {

	public var channels(default, null) : Int;
	public var samples(default, null) : Int;
	public var sampleRate(get, never) : Int;

	var bytes : haxe.io.Bytes;
	var file : OpusFilePtr;

	public function new( bytes : haxe.io.Bytes ) {
		this.bytes = bytes;
		file = file_open(bytes, bytes.length);
		if( file == null ) throw "Failed to open opus data";
		var c = 0, s = 0;
		file_info(file, c, s);
		channels = c;
		samples = s;
	}

	inline function get_sampleRate() {
		return 48000;
	}

	public function seek( sample : Int ) : Bool {
		return file_seek(file, sample);
	}

	public function read( out : haxe.io.Bytes, pos : Int, size : Int ) : Int {
		if( pos < 0 || size < 0 || pos + size > out.length ) throw haxe.io.Error.OutsideBounds;
		var output : hl.Bytes = out;
		return file_read(file, output.offset(pos), size);
	}

	public function decodeAll() : haxe.io.Bytes {
		if( !seek(0) ) throw "Failed to decode opus data";
		var out = haxe.io.Bytes.alloc(samples * channels * 2);
		var pos = 0;
		while( pos < out.length ) {
			var read = read(out, pos, out.length - pos);
			if( read < 0 ) throw "Failed to decode opus data";
			if( read == 0 ) break;
			pos += read;
		}
		return pos == out.length ? out : out.sub(0, pos);
	}

	public function close() {
		file_close(file);
	}

	@:hlNative("opus", "file_open") static function file_open( bytes : hl.Bytes, size : Int ) : OpusFilePtr {
		return null;
	}

	@:hlNative("opus", "file_info") static function file_info( o : OpusFilePtr, channels : hl.Ref<Int>, samples : hl.Ref<Int> ) : Void {
	}

	@:hlNative("opus", "file_seek") static function file_seek( o : OpusFilePtr, sample : Int ) : Bool {
		return false;
	}

	@:hlNative("opus", "file_read") static function file_read( o : OpusFilePtr, output : hl.Bytes, size : Int ) : Int {
		return 0;
	}

	@:hlNative("opus", "file_close") static function file_close( o : OpusFilePtr ) : Void {
	}

}
