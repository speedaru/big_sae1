package fr.univ_eiffel.jdict;

import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;

import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;

// the first line of a definitions file
public final class DefinitionsHeader {
    private DefinitionsHeader() { }

    public static Map<String, String> read(Path definitionsFile) throws IOException {
        ByteArrayOutputStream line = new ByteArrayOutputStream();
        try (InputStream in = new BufferedInputStream(Files.newInputStream(definitionsFile))) {
            int b;
            while ((b = in.read()) != -1 && b != '\n') {
                line.write(b);
            }
        }

        return new ObjectMapper().readValue(line.toByteArray(), new TypeReference<>() { });
    }
}
