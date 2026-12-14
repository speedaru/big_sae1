package fr.univ_eiffel.jdict;

import module java.base;

// how an entry is stored in the definitions file
public interface EntryCodec {
    byte[] encode(DictionaryEntry entry) throws IOException;

    DictionaryEntry decode(byte[] data) throws IOException;

    // the compression written in the file header, null when there is none
    String compression();

    static EntryCodec fromCompression(String compression) throws IOException {
        if (compression == null) {
            return new JsonEntryCodec();
        }

        return switch (compression) {
            case CompressedEntryCodec.COMPRESSION -> new CompressedEntryCodec(new JsonEntryCodec());
            default -> throw new IOException("unsupported compression: " + compression);
        };
    }
}
