// ... other imports and package declaration here ...

import javax.xml.parsers.SAXParserFactory;

/**
 * The <b>Resource Factory</b> associated with the package.
 */
public class ArchimateResourceFactory extends ResourceFactoryImpl {
    // ... constructors and other methods here ...

    /**
     * Creates an instance of the resource.
     */
    @Override
    public Resource createResource(URI uri) {
        ArchimateResource resource = new ArchimateResource(uri);

        ExtendedMetaData ext = new ConverterExtendedMetadata();

        resource.getDefaultLoadOptions().put(XMLResource.OPTION_EXTENDED_META_DATA, ext);
        resource.getDefaultSaveOptions().put(XMLResource.OPTION_EXTENDED_META_DATA, ext);

        // ... other settings here ...

        Map<String, Object> parserFeatures = new HashMap<>();
        // Disable DTD loading and external entity resolution to prevent XXE attacks
        parserFeatures.put("http://apache.org/xml/features/disallow-doctype-decl", Boolean.TRUE);
        parserFeatures.put("http://apache.org/xml/features/nonvalidating/load-external-dtd", Boolean.FALSE);
        parserFeatures.put("http://xml.org/sax/features/external-general-entities", Boolean.FALSE);
        parserFeatures.put("http://xml.org/sax/features/external-parameter-entities", Boolean.FALSE);

        try {
            SAXParserFactory spf = SAXParserFactory.newInstance();
            spf.setFeature("http://apache.org/xml/features/disallow-doctype-decl", true);
            spf.setFeature("http://xml.org/sax/features/external-general-entities", false);
            spf.setFeature("http://xml.org/sax/features/external-parameter-entities", false);
            XMLParser xmlParser = new SAXParserAdapter(spf.newSAXParser());
            resource.getDefaultLoadOptions().put(XMLResource.OPTION_PARSER, xmlParser);
        } catch (Exception e) {
            // Handle exception appropriately
        }

        return resource;
    }
} //ArchimateResourceFactory
