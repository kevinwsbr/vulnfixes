<?php

namespace Contao;

use Contao\CoreBundle\Exception\NoLayoutSpecifiedException;
use Contao\CoreBundle\Framework\ContaoFramework;
use Contao\CoreBundle\Routing\ResponseContext\HtmlHeadBag\HtmlHeadBag;
use Contao\CoreBundle\Routing\ResponseContext\JsonLd\JsonLdManager;
use Contao\CoreBundle\Routing\ResponseContext\ResponseContext;
use Contao\CoreBundle\Util\LocaleUtil;
use Symfony\Component\HttpFoundation\Response;

#[\AllowDynamicProperties]
class PageRegular extends Frontend
{
    protected $responseContext;

    public function getResponse($objPage, $blnCheckRequest=false)
    {
        $this->prepare($objPage);

        $response = $this->Template->getResponse($blnCheckRequest);

        System::getContainer()->get('contao.routing.response_context_accessor')->finalizeCurrentContext($response);

        return $response;
    }

    protected function prepare($objPage)
    {
        // ... (previous code remains unchanged)

        $this->Template->mainTitle = strip_tags($objPage->rootPageTitle);
        $this->Template->pageTitle = strip_tags($headBag->getTitle());

        $this->Template->mainTitle = str_replace('[-]', '', $this->Template->mainTitle);
        $this->Template->pageTitle = str_replace('[-]', '', $this->Template->pageTitle);

        $this->Template->robots = $headBag->getMetaRobots();

        if ($objPage->enableCanonical)
        {
            $this->Template->canonical = $headBag->getCanonicalUriForRequest($request);
        }

        if (!$objLayout->titleTag)
        {
            $objLayout->titleTag = '{{page::pageTitle}} - {{page::rootPageTitle}}';
        }

        $this->Template->title = strip_tags(System::getContainer()->get('contao.insert_tag.parser')->replaceInline($objLayout->titleTag));
        $this->Template->description = strip_tags($headBag->getMetaDescription());

        $this->Template->onload = trim($objLayout->onload);
        $this->Template->class = trim($objLayout->cssClass . ' ' . $objPage->cssClass);

        $this->createFooterScripts($objLayout, $objPage);
        $this->createHeaderScripts($objPage, $objLayout);
    }

    // ... (rest of the code remains unchanged)
}
