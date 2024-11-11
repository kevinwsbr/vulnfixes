/**
 * <p>
 * getTitleBarLabel.
 * </p>
 *
 * @param language a {@link java.lang.String} object.
 * @return a {@link java.lang.String} object.
 * @throws io.goobi.viewer.exceptions.IndexUnreachableException if any.
 * @throws io.goobi.viewer.exceptions.PresentationException if any.
 * @throws io.goobi.viewer.exceptions.DAOException if any.
 * @throws io.goobi.viewer.exceptions.ViewerConfigurationException if any.
 */
public String getTitleBarLabel(String language)
        throws IndexUnreachableException, PresentationException, DAOException, ViewerConfigurationException {
    if (navigationHelper == null) {
        return null;
    }

    if (PageType.getByName(navigationHelper.getCurrentPage()) != null
            && PageType.getByName(navigationHelper.getCurrentPage()).isDocumentPage() && viewManager != null) {
        // Prefer the label of the current TOC element
        TOC toc = getToc();
        if (toc != null && toc.getTocElements() != null && !toc.getTocElements().isEmpty()) {
            String label = null;
            String labelTemplate = "_DEFAULT";
            if (getViewManager() != null) {
                labelTemplate = getViewManager().getTopStructElement().getDocStructType();
            }
            if (DataManager.getInstance().getConfiguration().isDisplayAnchorLabelInTitleBar(labelTemplate)
                    && StringUtils.isNotBlank(viewManager.getAnchorPi())) {
                String prefix = DataManager.getInstance().getConfiguration().getAnchorLabelInTitleBarPrefix(labelTemplate);
                String suffix = DataManager.getInstance().getConfiguration().getAnchorLabelInTitleBarSuffix(labelTemplate);
                prefix = ViewerResourceBundle.getTranslation(prefix, Locale.forLanguageTag(language)).replace("_SPACE_", " ");
                suffix = ViewerResourceBundle.getTranslation(suffix, Locale.forLanguageTag(language)).replace("_SPACE_", " ");
                label = prefix + StringEscapeUtils.escapeHtml4(toc.getLabel(viewManager.getAnchorPi(), language)) + suffix + StringEscapeUtils.escapeHtml4(toc.getLabel(viewManager.getPi(), language));
            } else {
                label = StringEscapeUtils.escapeHtml4(toc.getLabel(viewManager.getPi(), language));
            }
            if (label != null) {
                return label;
            }
        }
        String label = viewManager.getTopStructElement().getLabel(selectedRecordLanguage);
        if (StringUtils.isNotEmpty(label)) {
            return StringEscapeUtils.escapeHtml4(label);
        }
    } else if (cmsBean != null && navigationHelper.isCmsPage()) {
        CMSPage cmsPage = cmsBean.getCurrentPage();
        if (cmsPage != null) {
            String cmsPageName = StringUtils.isNotBlank(cmsPage.getMenuTitle()) ? cmsPage.getMenuTitle() : cmsPage.getTitle();
            if (StringUtils.isNotBlank(cmsPageName)) {
                return StringEscapeUtils.escapeHtml4(cmsPageName);
            }
        }
    }

    if (navigationHelper.getCurrentPageType() != null) {
        PageType pageType = navigationHelper.getCurrentPageType();
        if (PageType.other.equals(pageType)) {
            String pageLabel = navigationHelper.getCurrentPage();
            if (StringUtils.isNotBlank(pageLabel)) {
                return Messages.translate(pageLabel, Locale.forLanguageTag(language));
            }
        }
        return Messages.translate(pageType.getLabel(), Locale.forLanguageTag(language));
    }

    return null;
}
