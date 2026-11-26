package fr.univ_eiffel.jdict;

import com.fasterxml.jackson.databind.ObjectMapper;

import java.io.BufferedOutputStream;
import java.io.Closeable;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;

// header line, then the list of entries
public final class DefinitionsWriter implements Closeable {
    private final OutputStream out;
    private final EntryCodec codec;
    private long position = 0;

    public DefinitionsWriter(Path file, Map<String, String> header, EntryCodec codec) throws IOException {
        this.out = new BufferedOutputStream(Files.newOutputStream(file));
        this.codec = codec;

        byte[] json = new ObjectMapper().writeValueAsBytes(header);
        write(json);
        write(new byte[] {'\n'});
    }

    // returns where the entry is in the file
    public IndexEntry append(DictionaryEntry entry) throws IOException {
        byte[] data = codec.encode(entry);
        long start = position;
        write(data);

        long end = position - 1;
        if (end > Integer.MAX_VALUE) {
            throw new IOException("definitions file too large for 4 byte positions");
        }
        return new IndexEntry((int)start, (int)end);
    }

    private void write(byte[] data) throws IOException {
        out.write(data);
        position += data.length;
    }

    @Override
    public void close() throws IOException {
        out.close();
    }
}
