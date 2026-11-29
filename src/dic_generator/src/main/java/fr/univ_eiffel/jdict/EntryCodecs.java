package fr.univ_eiffel.jdict;

import java.io.IOException;

// picks the codec from the compression named in the file header
public final class EntryCodecs {
    private EntryCodecs() { }

    // null means no compression
    public static EntryCodec forCompression(String compression) throws IOException {
        if (compression == null) {
            return new JsonEntryCodec();
        }
        if (compression.equals(CompressedEntryCodec.COMPRESSION)) {
            return new CompressedEntryCodec(new JsonEntryCodec());
        }
        throw new IOException("unsupported compression: " + compression);
    }
}
