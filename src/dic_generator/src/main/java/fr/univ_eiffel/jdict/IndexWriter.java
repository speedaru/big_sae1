package fr.univ_eiffel.jdict;

import java.io.BufferedOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

public final class IndexWriter {
    static final String HEADER = "DICTINDX";

    // entries must already be sorted
    public void write(Path file, List<IndexEntry> entries) throws IOException {
        try (DataOutputStream out = new DataOutputStream(new BufferedOutputStream(Files.newOutputStream(file)))) {
            out.write(HEADER.getBytes(StandardCharsets.US_ASCII));
            for (IndexEntry entry : entries) {
                out.writeInt(entry.start());
                out.writeInt(entry.end());
            }
        }
    }
}
