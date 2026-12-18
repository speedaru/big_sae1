package fr.univ_eiffel.jdict;

import module java.base;

public class ZlibCodec {
    private static final int BUFFER_SIZE = 4096;

    public byte[] compress(byte[] data) {
        Deflater deflater = new Deflater();
        try {
            deflater.setInput(data);
            deflater.finish();

            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[BUFFER_SIZE];
            while (!deflater.finished()) {
                int length = deflater.deflate(buffer);
                out.write(buffer, 0, length);
            }
            return out.toByteArray();
        }
        finally {
            deflater.end();
        }
    }

    public byte[] decompress(byte[] data) throws DataFormatException {
        Inflater inflater = new Inflater();
        try {
            inflater.setInput(data);

            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[BUFFER_SIZE];
            while (!inflater.finished()) {
                int length = inflater.inflate(buffer);
                // nothing came out, the data is not finished and nothing more can come out
                if (length == 0 && !inflater.finished() && (inflater.needsInput() || inflater.needsDictionary())) {
                    throw new DataFormatException("truncated zlib data");
                }
                out.write(buffer, 0, length);
            }
            return out.toByteArray();
        }
        finally {
            inflater.end();
        }
    }
}
