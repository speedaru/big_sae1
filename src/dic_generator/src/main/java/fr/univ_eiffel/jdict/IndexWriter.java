package fr.univ_eiffel.jdict;

import module java.base;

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
