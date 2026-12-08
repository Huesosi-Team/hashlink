package opus;

class Opus {

	public static function getVersionString() : String {
		return @:privateAccess String.fromUTF8(version());
	}

	public static function getDecodedBytes( bytes : haxe.io.Bytes ) : haxe.io.Bytes {
		var file = new OpusFile(bytes);
		var out = file.decodeAll();
		file.close();
		return out;
	}

	@:hlNative("opus", "version") static function version() : hl.Bytes {
		return null;
	}

}
