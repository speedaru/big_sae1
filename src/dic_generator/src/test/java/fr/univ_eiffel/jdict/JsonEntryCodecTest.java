package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

class JsonEntryCodecTest {
    private final JsonEntryCodec codec = new JsonEntryCodec();

    private static DictionaryEntry plage() {
        Map<String, List<String>> definitions = new LinkedHashMap<>();
        definitions.put("verbe", List.of("''Première personne de'' [[plager]]."));
        definitions.put("nom", List.of("Étendue de [[sable]].", "Un \"disque\"."));
        return new DictionaryEntry("plage", definitions);
    }

    @Test
    void writesOneJsonLineLikeTheSubject() throws IOException {
        String line = new String(codec.encode(plage()), StandardCharsets.UTF_8);

        assertEquals("{\"title\":\"plage\",\"definitions\":{\"verbe\":[\"''Première personne de'' [[plager]].\"],"
                + "\"nom\":[\"Étendue de [[sable]].\",\"Un \\\"disque\\\".\"]}}\n", line);
    }

    @Test
    void roundTripsAnEntryAndKeepsTheOrderOfTheTypes() throws IOException {
        DictionaryEntry decoded = codec.decode(codec.encode(plage()));

        assertEquals(plage(), decoded);
        assertEquals(List.of("verbe", "nom"), List.copyOf(decoded.definitions().keySet()));
    }

    @Test
    void decodesALineWrittenByHand() throws IOException {
        byte[] line = "{\"title\":\"congres\",\"definitions\":{\"nom\":[\"Pluriel de congre.\"]}}\n"
                .getBytes(StandardCharsets.UTF_8);

        assertEquals(new DictionaryEntry("congres", Map.of("nom", List.of("Pluriel de congre."))), codec.decode(line));
    }

    @Test
    void rejectsBrokenJson() {
        assertThrows(IOException.class, () -> codec.decode("{\"title\":".getBytes(StandardCharsets.UTF_8)));
    }
}
