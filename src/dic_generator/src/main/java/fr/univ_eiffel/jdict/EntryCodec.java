package fr.univ_eiffel.jdict;

import java.io.IOException;

// how an entry is stored in the definitions file
public interface EntryCodec {
    byte[] encode(DictionaryEntry entry) throws IOException;

    DictionaryEntry decode(byte[] data) throws IOException;

    // the compression written in the file header, null when there is none
    default String compression() {
        return null;
    }
}
