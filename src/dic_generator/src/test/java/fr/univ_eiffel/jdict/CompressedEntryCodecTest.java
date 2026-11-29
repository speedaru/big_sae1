package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.io.IOException;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class CompressedEntryCodecTest {
    private final EntryCodec plain = new JsonEntryCodec();
    private final EntryCodec compressed = new CompressedEntryCodec(plain);

    private DictionaryEntry entry() {
        return new DictionaryEntry("plage", Map.of("nom", List.of("Étendue de sable.", "Étendue de sable.", "Étendue de sable.")));
    }

    @Test
    void decodesWhatItEncodes() throws IOException {
        assertEquals(entry(), compressed.decode(compressed.encode(entry())));
    }

    @Test
    void encodedEntriesAreSmallerThanPlainJson() throws IOException {
        assertTrue(compressed.encode(entry()).length < plain.encode(entry()).length);
    }

    @Test
    void namesItsCompressionForTheHeader() {
        assertEquals("zlib", compressed.compression());
        assertEquals(null, plain.compression());
    }

    @Test
    void rejectsDataThatIsNotCompressed() throws IOException {
        assertThrows(IOException.class, () -> compressed.decode(plain.encode(entry())));
    }

    @Test
    void picksTheCodecFromTheHeaderValue() throws IOException {
        assertTrue(EntryCodecs.forCompression(null) instanceof JsonEntryCodec);
        assertTrue(EntryCodecs.forCompression("zlib") instanceof CompressedEntryCodec);
        assertThrows(IOException.class, () -> EntryCodecs.forCompression("lzma"));
    }
}
