require './chiprobe.so'
actual = ChiProbe.value
expected = 'CHICAGO_NATIVE_EXTENSION_OK'
abort "EXTENSION_MISMATCH #{actual.inspect}" unless actual == expected
puts actual
