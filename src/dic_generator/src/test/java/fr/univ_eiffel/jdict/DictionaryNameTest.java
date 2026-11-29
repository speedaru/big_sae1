package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.nio.file.Path;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class DictionaryNameTest {
    @Test
    void plainNameIsNotCompressed() {
        DictionaryName name = DictionaryName.parse("data/definitions");

        assertFalse(name.compressed());
        assertEquals(Path.of("data/definitions.dict"), name.definitionsFile());
        assertEquals(Path.of("data/definitions.index"), name.indexFile());
    }

    @Test
    void prefixSelectsCompressionAndIsNotPartOfTheFileName() {
        DictionaryName name = DictionaryName.parse("compressed:definitions");

        assertTrue(name.compressed());
        assertEquals(Path.of("definitions.dict"), name.definitionsFile());
        assertEquals(Path.of("definitions.index"), name.indexFile());
    }
}
