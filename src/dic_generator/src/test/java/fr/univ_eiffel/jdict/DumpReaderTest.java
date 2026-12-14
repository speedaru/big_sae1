package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class DumpReaderTest {
    private List<WikiPage> read(InputStream xml) throws XMLStreamException {
        List<WikiPage> pages = new ArrayList<>();
        try (DumpReader reader = new DumpReader(xml)) {
            WikiPage page;
            while ((page = reader.nextPage()) != null) {
                pages.add(page);
            }
        }
        return pages;
    }

    private List<WikiPage> read(String xml) throws XMLStreamException {
        return read(new ByteArrayInputStream(xml.getBytes(StandardCharsets.UTF_8)));
    }

    @Test
    void readsOnlyTheWordPagesOfTheSample() throws IOException, XMLStreamException {
        List<WikiPage> pages;
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            pages = read(in);
        }

        List<String> titles = pages.stream().map(WikiPage::title).toList();
        assertEquals(List.of("plage", "congres", "congrès", "Congrès", "chat", "être",
                "Paris", "peut-être", "cœur", "avions"), titles);
    }

    @Test
    void keepsTheMediaWikiTextOfAPage() throws IOException, XMLStreamException {
        List<WikiPage> pages;
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            pages = read(in);
        }

        String text = pages.get(0).text();
        assertTrue(text.contains("== {{langue|fr}} =="));
        assertTrue(text.contains("# [[étendue|Étendue]] de [[sable]]"));
        assertTrue(text.contains("{{langue|de}}"));
    }

    @Test
    void decodesXmlEscapesInTheText() throws XMLStreamException {
        List<WikiPage> pages = read("<mediawiki><page><title>a</title><ns>0</ns>"
                + "<revision><text>x &lt;b&gt; &amp; y</text></revision></page></mediawiki>");

        assertEquals("x <b> & y", pages.get(0).text());
    }

    @Test
    void skipsPagesOutsideTheMainNamespace() throws XMLStreamException {
        List<WikiPage> pages = read("<mediawiki>"
                + "<page><title>Modèle:x</title><ns>10</ns><revision><text>t</text></revision></page>"
                + "<page><title>mot</title><ns>0</ns><revision><text>t</text></revision></page>"
                + "<page><title>Discussion:mot</title><ns>1</ns><revision><text>t</text></revision></page>"
                + "</mediawiki>");

        assertEquals(1, pages.size());
        assertEquals("mot", pages.get(0).title());
    }

    @Test
    void readsARedirectPageAndAnEmptyText() throws XMLStreamException {
        List<WikiPage> pages = read("<mediawiki><page><title>a</title><ns>0</ns>"
                + "<redirect title=\"b\" /><revision><text xml:space=\"preserve\" /></revision></page></mediawiki>");

        assertEquals(1, pages.size());
        assertEquals("a", pages.get(0).title());
        assertEquals("", pages.get(0).text());
    }

    @Test
    void readsAVeryLongText() throws XMLStreamException {
        String line = "&lt;span style=&quot;font-size:20px;&quot;&gt;[[㲱]], [[氌]]&lt;/span&gt;\n\n";
        List<WikiPage> pages = read("<mediawiki><page><title>long</title><ns>0</ns>"
                + "<revision><text>" + line.repeat(20_000) + "</text></revision></page></mediawiki>");

        assertEquals(1, pages.size());
        assertEquals(40_000, pages.get(0).text().lines().count());
        assertTrue(pages.get(0).text().startsWith("<span style=\"font-size:20px;\">"));
    }

    @Test
    void dumpWithoutPagesGivesNothing() throws XMLStreamException {
        assertEquals(0, read("<mediawiki><siteinfo><sitename>x</sitename></siteinfo></mediawiki>").size());
    }

    @Test
    void rejectsBrokenXml() {
        assertThrows(XMLStreamException.class, () -> read("<mediawiki><page><title>a</ti"));
    }
}
