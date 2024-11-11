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
        $GLOBALS['TL_KEYWORDS'] = '';
        $GLOBALS['TL_LANGUAGE'] = LocaleUtil::formatAsLanguageTag($objPage->language);

        $locale = LocaleUtil::formatAsLocale($objPage->language);

        $container = System::getContainer();
        $container->get('translator')->setLocale($locale);

        $request = $container->get('request_stack')->getCurrentRequest();
        $request->setLocale($locale);

        $this->responseContext = $container->get('contao.routing.response_context_factory')->createContaoWebpageResponseContext($objPage);
        $blnShowUnpublished = $container->get('contao.security.token_checker')->isPreviewMode();

        System::loadLanguageFile('default');

        $this->setStaticUrls();

        $objLayout = $this->getPageLayout($objPage);

        $objTheme = $objLayout->getRelated('pid');

        $container->get('contao.image.picture_factory')->setDefaultDensities($objLayout->defaultImageDensities);
        $container->get('contao.image.preview_factory')->setDefaultDensities($objLayout->defaultImageDensities);

        $objPage->layoutId = $objLayout->id;

        $objPage->template = $objLayout->template ?: 'fe_page';
        $objPage->templateGroup = $objTheme->templates ?? null;

        $objPage->minifyMarkup = $objLayout->minifyMarkup;

        $this->createTemplate($objPage, $objLayout);

        $arrCustomSections = array();
        $arrSections = array('header', 'left', 'right', 'main', 'footer');
        $arrModules = StringUtil::deserialize($objLayout->modules);
        $arrModuleIds = array();

        foreach ($arrModules as $module)
        {
            if ($module['enable'] ?? null)
            {
                $arrModuleIds[] = (int) $module['mod'];
            }
        }

        $objModules = ModuleModel::findMultipleByIds($arrModuleIds);

        if ($objModules !== null || \in_array(0, $arrModuleIds, true))
        {
            $arrMapper = array();

            if ($objModules !== null)
            {
                while ($objModules->next())
                {
                    $arrMapper[$objModules->id] = $objModules->current();
                }
            }

            foreach ($arrModules as $arrModule)
            {
                if (!$blnShowUnpublished && !($arrModule['enable'] ?? null))
                {
                    continue;
                }

                if ($arrModule['mod'] > 0 && isset($arrMapper[$arrModule['mod']]))
                {
                    $arrModule['mod'] = $arrMapper[$arrModule['mod']];
                }

                if (\in_array($arrModule['col'], $arrSections))
                {
                    if ($objLayout->rows != '2rwh' && $objLayout->rows != '3rw' && $arrModule['col'] == 'header')
                    {
                        continue;
                    }

                    if ($objLayout->cols != '2cll' && $objLayout->cols != '3cl' && $arrModule['col'] == 'left')
                    {
                        continue;
                    }

                    if ($objLayout->cols != '2clr' && $objLayout->cols != '3cl' && $arrModule['col'] == 'right')
                    {
                        continue;
                    }

                    if ($objLayout->rows != '2rwf' && $objLayout->rows != '3rw' && $arrModule['col'] == 'footer')
                    {
                        continue;
                    }

                    $this->Template->{$arrModule['col']} .= $this->getFrontendModule($arrModule['mod'], $arrModule['col']);
                }
                else
                {
                    if (!isset($arrCustomSections[$arrModule['col']]))
                    {
                        $arrCustomSections[$arrModule['col']] = '';
                    }

                    $arrCustomSections[$arrModule['col']] .= $this->getFrontendModule($arrModule['mod'], $arrModule['col']);
                }
            }
        }

        $this->Template->sections = $arrCustomSections;

        if ((\ResourceBundle::create($locale, 'ICUDATA', true)['layout']['characters'] ?? null) == 'right-to-left')
        {
            $this->Template->isRTL = true;
        }

        if (isset($GLOBALS['TL_HOOKS']['generatePage']) && \is_array($GLOBALS['TL_HOOKS']['generatePage']))
        {
            foreach ($GLOBALS['TL_HOOKS']['generatePage'] as $callback)
            {
                $this->import($callback[0]);
                $this->{$callback[0]}->{$callback[1]}($objPage, $objLayout, $this);
            }
        }

        $headBag = $this->responseContext->get(HtmlHeadBag::class);

        $this->Template->mainTitle = $objPage->rootPageTitle;
        $this->Template->pageTitle = htmlspecialchars($headBag->getTitle());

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
        $this->Template->description = htmlspecialchars($headBag->getMetaDescription());

        $this->Template->onload = trim($objLayout->onload);
        $this->Template->class = trim($objLayout->cssClass . ' ' . $objPage->cssClass);

        $this->createFooterScripts($objLayout, $objPage);
        $this->createHeaderScripts($objPage, $objLayout);
    }

    protected function getPageLayout($objPage)
    {
        $objLayout = LayoutModel::findByPk($objPage->layout);

        if (null === $objLayout)
        {
            System::getContainer()->get('monolog.logger.contao.error')->error('Could not find layout ID "' . $objPage->layout . '"');

            throw new NoLayoutSpecifiedException('No layout specified');
        }

        $objPage->hasJQuery = $objLayout->addJQuery;
        $objPage->hasMooTools = $objLayout->addMooTools;

        if (isset($GLOBALS['TL_HOOKS']['getPageLayout']) && \is_array($GLOBALS['TL_HOOKS']['getPageLayout']))
        {
            foreach ($GLOBALS['TL_HOOKS']['getPageLayout'] as $callback)
            {
                $this->import($callback[0]);
                $this->{$callback[0]}->{$callback[1]}($objPage, $objLayout, $this);
            }
        }

        return $objLayout;
    }

    protected function createTemplate($objPage, $objLayout)
    {
        $this->Template = new FrontendTemplate($objPage->template);
        $this->Template->viewport = '';
        $this->Template->framework = '';

        $arrFramework = StringUtil::deserialize($objLayout->framework);

        if (\is_array($arrFramework) && \in_array('layout.css', $arrFramework))
        {
            $strFramework = '';

            if (\in_array('responsive.css', $arrFramework))
            {
                $this->Template->viewport = '<meta name="viewport" content="width=device-width,initial-scale=1.0">' . "\n";
            }

            if ($objLayout->static)
            {
                $arrSize = StringUtil::deserialize($objLayout->width);

                if (isset($arrSize['value']) && $arrSize['value'] && $arrSize['value'] >= 0)
                {
                    $arrMargin = array('left'=>'0 auto 0 0', 'center'=>'0 auto', 'right'=>'0 0 0 auto');
                    $strFramework .= sprintf('#wrapper{width:%s;margin:%s}', $arrSize['value'] . $arrSize['unit'], $arrMargin[$objLayout->align]);
                }
            }

            if ($objLayout->rows == '2rwh' || $objLayout->rows == '3rw')
            {
                $arrSize = StringUtil::deserialize($objLayout->headerHeight);

                if (isset($arrSize['value']) && $arrSize['value'] && $arrSize['value'] >= 0)
                {
                    $strFramework .= sprintf('#header{height:%s}', $arrSize['value'] . $arrSize['unit']);
                }
            }

            $strContainer = '';

            if ($objLayout->cols == '2cll' || $objLayout->cols == '3cl')
            {
                $arrSize = StringUtil::deserialize($objLayout->widthLeft);

                if (isset($arrSize['value']) && $arrSize['value'] && $arrSize['value'] >= 0)
                {
                    $strFramework .= sprintf('#left{width:%s;right:%s}', $arrSize['value'] . $arrSize['unit'], $arrSize['value'] . $arrSize['unit']);
                    $strContainer .= sprintf('padding-left:%s;', $arrSize['value'] . $arrSize['unit']);
                }
            }

            if ($objLayout->cols == '2clr' || $objLayout->cols == '3cl')
            {
                $arrSize = StringUtil::deserialize($objLayout->widthRight);

                if (isset($arrSize['value']) && $arrSize['value'] && $arrSize['value'] >= 0)
                {
                    $strFramework .= sprintf('#right{width:%s}', $arrSize['value'] . $arrSize['unit']);
                    $strContainer .= sprintf('padding-right:%s;', $arrSize['value'] . $arrSize['unit']);
                }
            }

            if ($strContainer)
            {
                $strFramework .= sprintf('#container{%s}', substr($strContainer, 0, -1));
            }

            if ($objLayout->rows == '2rwf' || $objLayout->rows == '3rw')
            {
                $arrSize = StringUtil::deserialize($objLayout->footerHeight);

                if (isset($arrSize['value']) && $arrSize['value'] && $arrSize['value'] >= 0)
                {
                    $strFramework .= sprintf('#footer{height:%s}', $arrSize['value'] . $arrSize['unit']);
                }
            }

            if ($strFramework)
            {
                $this->Template->framework = Template::generateInlineStyle($strFramework) . "\n";
            }
        }

        if ($objLayout->viewport)
        {
            $this->Template->viewport = '<meta name="viewport" content="' . $objLayout->viewport . '">' . "\n";
        }

        $this->Template->mooScripts = '';

        if (isset($GLOBALS['TL_JAVASCRIPT']) && \is_array($GLOBALS['TL_JAVASCRIPT']))
        {
            $arrAppendJs = $GLOBALS['TL_JAVASCRIPT'];
            $GLOBALS['TL_JAVASCRIPT'] = array();
        }
        else
        {
            $arrAppendJs = array();
            $GLOBALS['TL_JAVASCRIPT'] = array();
        }

        if ($objLayout->addJQuery)
        {
            $GLOBALS['TL_JAVASCRIPT'][] = 'assets/jquery/js/jquery.min.js|static';
        }

        if ($objLayout->addMooTools)
        {
            $GLOBALS['TL_JAVASCRIPT'][] = 'assets/mootools/js/mootools.min.js|static';
        }

        if (!empty($arrAppendJs))
        {
            $GLOBALS['TL_JAVASCRIPT'] = array_merge($GLOBALS['TL_JAVASCRIPT'], $arrAppendJs);
        }

        $this->Template->header = '';
        $this->Template->left = '';
        $this->Template->main = '';
        $this->Template->right = '';
        $this->Template->footer = '';

        $this->Template->sections = array();
        $this->Template->positions = array();

        if ($objLayout->sections)
        {
            $arrPositions = array();
            $arrSections = StringUtil::deserialize($objLayout->sections);

            if (!empty($arrSections) && \is_array($arrSections))
            {
                foreach ($arrSections as $v)
                {
                    $arrPositions[$v['position']][$v['id']] = $v;
                }
            }

            $this->Template->positions = $arrPositions;
        }

        if ($objPage->alwaysLoadFromCache)
        {
            $GLOBALS['TL_BODY'][] = sprintf('<img src="%s" width="1" height="1" class="invisible" alt aria-hidden="true" onload="this.parentNode.removeChild(this)">', System::getContainer()->get('router')->generate('contao_frontend_check_cookies'));
            $GLOBALS['TL_BODY'][] = sprintf('<script src="%s" async></script>', System::getContainer()->get('router')->generate('contao_frontend_request_token_script'));
        }

        $this->Template->layout = $objLayout;
        $this->Template->language = $GLOBALS['TL_LANGUAGE'];
        $this->Template->charset = System::getContainer()->getParameter('kernel.charset');
        $this->Template->base = Environment::get('base');
        $this->Template->isRTL = false;
    }

    protected function createHeaderScripts($objPage, $objLayout)
    {
        $strStyleSheets = '';
        $strCcStyleSheets = '';
        $arrStyleSheets = StringUtil::deserialize($objLayout->stylesheet);
        $arrFramework = StringUtil::deserialize($objLayout->framework);

        if (\is_array($arrFramework))
        {
            foreach ($arrFramework as $strFile)
            {
                if ($strFile != 'tinymce.css')
                {
                    $GLOBALS['TL_FRAMEWORK_CSS'][] = 'assets/contao/css/' . basename($strFile, '.css') . '.min.css';
                }
            }
        }

        if (!isset($GLOBALS['TL_USER_CSS']) || !\is_array($GLOBALS['TL_USER_CSS']))
        {
            $GLOBALS['TL_USER_CSS'] = array();
        }

        if (\is_array($arrStyleSheets) && isset($arrStyleSheets[0]))
        {
            $objStylesheets = StyleSheetModel::findByIds($arrStyleSheets);

            if ($objStylesheets !== null)
            {
                while ($objStylesheets->next())
                {
                    $media = implode(',', StringUtil::deserialize($objStylesheets->media));

                    if ($objStylesheets->mediaQuery)
                    {
                        $media = $objStylesheets->mediaQuery;
                    }

                    if ($objStylesheets->cc || ($objStylesheets->hasFontFace && $media != 'all'))
                    {
                        $strStyleSheet = '';

                        if ($objStylesheets->type == 'external')
                        {
                            $objFile = FilesModel::findByPk($objStylesheets->singleSRC);

                            if ($objFile !== null)
                            {
                                $strStyleSheet = Template::generateStyleTag(Controller::addFilesUrlTo($objFile->path), $media, null);
                            }
                        }
                        else
                        {
                            $strStyleSheet = Template::generateStyleTag(Controller::addAssetsUrlTo('assets/css/' . $objStylesheets->name . '.css'), $media, max($objStylesheets->tstamp, $objStylesheets->tstamp2, $objStylesheets->tstamp3));
                        }

                        if ($objStylesheets->cc)
                        {
                            $strStyleSheet = '<!--[' . $objStylesheets->cc . ']>' . $strStyleSheet . '<![endif]-->';
                        }

                        $strCcStyleSheets .= $strStyleSheet . "\n";
                    }
                    elseif ($objStylesheets->type == 'external')
                    {
                        $objFile = FilesModel::findByPk($objStylesheets->singleSRC);

                        if ($objFile !== null)
                        {
                            $GLOBALS['TL_USER_CSS'][] = $objFile->path . '|' . $media . '|static';
                        }
                    }
                    else
                    {
                        $GLOBALS['TL_USER_CSS'][] = 'assets/css/' . $objStylesheets->name . '.css|' . $media . '|static|' . max($objStylesheets->tstamp, $objStylesheets->tstamp2, $objStylesheets->tstamp3);
                    }
                }
            }
        }

        $arrExternal = StringUtil::deserialize($objLayout->external);

        if (!empty($arrExternal) && \is_array($arrExternal))
        {
            $objFiles = FilesModel::findMultipleByUuids($arrExternal);
            $projectDir = System::getContainer()->getParameter('kernel.project_dir');

            if ($objFiles !== null)
            {
                $arrFiles = array();

                while ($objFiles->next())
                {
                    if (file_exists($projectDir . '/' . $objFiles->path))
                    {
                        $arrFiles[] = $objFiles->path . '|static';
                    }
                }

                if ($objLayout->loadingOrder == 'external_first')
                {
                    array_splice($GLOBALS['TL_USER_CSS'], 0, 0, $arrFiles);
                }
                else
                {
                    array_splice($GLOBALS['TL_USER_CSS'], \count($GLOBALS['TL_USER_CSS']), 0, $arrFiles);
                }
            }
        }

        $nonce = ContaoFramework::getNonce();

        $strStyleSheets .= "[[TL_CSS_$nonce]]";

        $strStyleSheets .= $strCcStyleSheets;

        $strHeadTags = "[[TL_HEAD_$nonce]]";

        if ($objLayout->analytics)
        {
            $arrAnalytics = StringUtil::deserialize($objLayout->analytics, true);

            foreach ($arrAnalytics as $strTemplate)
            {
                if ($strTemplate)
                {
                    $objTemplate = new FrontendTemplate($strTemplate);
                    $strHeadTags .= $objTemplate->parse();
                }
            }
        }

        if ($strHead = trim($objLayout->head ?? ''))
        {
            $strHeadTags .= $strHead . "\n";
        }

        $this->Template->stylesheets = $strStyleSheets;
        $this->Template->head = $strHeadTags;
    }

    protected function createFooterScripts($objLayout, $objPage = null)
    {
        $strScripts = '';
        $nonce = ContaoFramework::getNonce();

        if ($objLayout->addJQuery)
        {
            $arrJquery = StringUtil::deserialize($objLayout->jquery, true);

            foreach ($arrJquery as $strTemplate)
            {
                if ($strTemplate)
                {
                    $objTemplate = new FrontendTemplate($strTemplate);
                    $strScripts .= $objTemplate->parse();
                }
            }

            $strScripts .= "[[TL_JQUERY_$nonce]]";
        }

        if ($objLayout->addMooTools)
        {
            $arrMootools = StringUtil::deserialize($objLayout->mootools, true);

            foreach ($arrMootools as $strTemplate)
            {
                if ($strTemplate)
                {
                    $objTemplate = new FrontendTemplate($strTemplate);
                    $strScripts .= $objTemplate->parse();
                }
            }

            $strScripts .= "[[TL_MOOTOOLS_$nonce]]";
        }

        if ($objLayout->scripts)
        {
            $arrScripts = StringUtil::deserialize($objLayout->scripts, true);

            foreach ($arrScripts as $strTemplate)
            {
                if ($strTemplate)
                {
                    $objTemplate = new FrontendTemplate($strTemplate);
                    $strScripts .= $objTemplate->parse();
                }
            }
        }

        $strScripts .= "[[TL_BODY_$nonce]]";

        $arrExternalJs = StringUtil::deserialize($objLayout->externalJs);

        $objFiles = FilesModel::findMultipleByUuids($arrExternalJs);
        $projectDir = System::getContainer()->getParameter('kernel.project_dir');

        if ($objFiles !== null)
        {
            while ($objFiles->next())
            {
                if (file_exists($projectDir . '/' . $objFiles->path))
                {
                    $strScripts .= Template::generateScriptTag($objFiles->path, false, null);
                }
            }
        }

        if ($objLayout->script)
        {
            $strScripts .= "\n" . trim($objLayout->script) . "\n";
        }

        $this->Template->mootools = $strScripts;

        $this->Template->jsonLdScripts = function ()
        {
            if (!$this->responseContext->isInitialized(JsonLdManager::class))
            {
                return '';
            }

            $jsonLdManager = $this->responseContext->get(JsonLdManager::class);

            return $jsonLdManager->collectFinalScriptFromGraphs();
        };
    }
}

class_alias(PageRegular::class, 'PageRegular');
