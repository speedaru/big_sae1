package fr.univ_eiffel.jdict;

import module java.base;

import javax.xml.stream.XMLInputFactory;
import javax.xml.stream.XMLStreamConstants;
import javax.xml.stream.XMLStreamException;
import javax.xml.stream.XMLStreamReader;

// reads the pages of a dump one after the other
public final class DumpReader implements AutoCloseable {
    private static final int WORD_NAMESPACE = 0;

    private final XMLStreamReader reader;

    public DumpReader(InputStream xml) throws XMLStreamException {
        Objects.requireNonNull(xml);

        XMLInputFactory factory = XMLInputFactory.newFactory();
        factory.setProperty(XMLInputFactory.SUPPORT_DTD, false);
        factory.setProperty(XMLInputFactory.IS_SUPPORTING_EXTERNAL_ENTITIES, false);
        // no DTD means no custom entities, the default limits would only reject the very long pages
        factory.setProperty("jdk.xml.maxGeneralEntitySizeLimit", 0);
        factory.setProperty("jdk.xml.totalEntitySizeLimit", 0);
        factory.setProperty("jdk.xml.entityExpansionLimit", 0);

        reader = factory.createXMLStreamReader(xml);
    }

    // the next page of the main namespace, null at the end of the dump
    public WikiPage nextPage() throws XMLStreamException {
        boolean inPage = false;
        String title = "";
        String text = "";
        int namespace = -1;

        while (reader.hasNext()) {
            int event = reader.next();

            if (event == XMLStreamConstants.START_ELEMENT) {
                String name = reader.getLocalName();
                if (name.equals("page")) {
                    inPage = true;
                    title = "";
                    text = "";
                    namespace = -1;
                }
                else if (inPage && name.equals("title")) {
                    title = reader.getElementText();
                }
                else if (inPage && name.equals("ns")) {
                    namespace = Integer.parseInt(reader.getElementText().trim());
                }
                else if (inPage && name.equals("text")) {
                    text = reader.getElementText();
                }
            }
            else if (event == XMLStreamConstants.END_ELEMENT && reader.getLocalName().equals("page")) {
                if (namespace == WORD_NAMESPACE) {
                    return new WikiPage(title, text);
                }
                inPage = false;
            }
        }
        return null;
    }

    @Override
    public void close() throws XMLStreamException {
        reader.close();
    }
}
