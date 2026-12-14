package fr.univ_eiffel.jdict;

import module java.base;

// compresses what another codec produces
public final class CompressedEntryCodec implements EntryCodec {
    public static final String COMPRESSION = "zlib";

    private final EntryCodec inner;
    private final ZlibCodec zlib = new ZlibCodec();

    public CompressedEntryCodec(EntryCodec inner) {
        this.inner = Objects.requireNonNull(inner);
    }

    @Override
    public byte[] encode(DictionaryEntry entry) throws IOException {
        return zlib.compress(inner.encode(entry));
    }

    @Override
    public DictionaryEntry decode(byte[] data) throws IOException {
        try {
            return inner.decode(zlib.decompress(data));
        }
        catch (DataFormatException e) {
            throw new IOException("corrupt compressed entry: " + e.getMessage(), e);
        }
    }

    @Override
    public String compression() {
        return COMPRESSION;
    }
}
