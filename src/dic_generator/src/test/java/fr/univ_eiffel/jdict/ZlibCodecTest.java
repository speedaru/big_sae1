package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.zip.DataFormatException;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class ZlibCodecTest {
    private final ZlibCodec codec = new ZlibCodec();

    @Test
    void roundTripsAJsonLine() throws DataFormatException {
        byte[] data = "{\"title\":\"plage\",\"definitions\":{\"nom\":[\"étendue de sable\"]}}".getBytes(StandardCharsets.UTF_8);

        assertArrayEquals(data, codec.decompress(codec.compress(data)));
    }

    @Test
    void roundTripsEmptyData() throws DataFormatException {
        assertArrayEquals(new byte[0], codec.decompress(codec.compress(new byte[0])));
    }

    @Test
    void roundTripsDataLargerThanTheBuffer() throws DataFormatException {
        byte[] data = new byte[100_000];
        for (int i = 0; i < data.length; i++) {
            data[i] = (byte) (i * 31 + i / 7);
        }

        assertArrayEquals(data, codec.decompress(codec.compress(data)));
    }

    @Test
    void compressesRepeatedText() {
        byte[] data = "congres ".repeat(1000).getBytes(StandardCharsets.UTF_8);

        assertTrue(codec.compress(data).length < data.length / 10);
    }

    @Test
    void rejectsGarbage() {
        assertThrows(DataFormatException.class, () -> codec.decompress("not zlib data".getBytes(StandardCharsets.US_ASCII)));
    }

    @Test
    void rejectsTruncatedData() {
        byte[] compressed = codec.compress("congres ".repeat(1000).getBytes(StandardCharsets.UTF_8));
        byte[] truncated = Arrays.copyOf(compressed, compressed.length / 2);

        assertThrows(DataFormatException.class, () -> codec.decompress(truncated));
    }
}
