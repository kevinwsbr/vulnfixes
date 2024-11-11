 public function get_page_layout()
    {

        $id = request()->input('id');
        $tool = request()->input('tool', false);
        if (!$id) {
            $id = PAGE_ID;
        } else {
            define("PAGE_ID", $id);
        }

        $page = get_content_by_id($id);

        // dd($page);
        if (isset($page['layout_file'])) {
            if ($page['layout_file'] == 'blank') {
                return response('');
            }
        } else {
            $page = array();
        }

        $standalone_edit = false;
        if (!defined('MW_API_CALL')) {
            define('MW_API_CALL', true);
            $standalone_edit = true;
        }

        if (isset($page['content'])) {
            $layout = $page['content'];
        } else {
            //    $page['parent']= get_content_by_id(10);
            if (isset($page['template'])) {
                if ($page['template'] == 'inherit') {
                    $page['template'] = false;
                } elseif ($page['template'] != false) {
                    //  $page = get_content_by_id(10);

                    $t = get_content_by_id($page['template']);
                    if (isset($t['template'])) {
                        $pt = get_content_by_id($t['template']);
                        if (is_array($pt)) {
//                            $page = array_merge($pt, $t);
                            $page['parent'] = $pt;

                        } else {
                            //  $page = $t;
                            $page['parent'] = false;
                        }
                    } else {
//                        $page = $t;
                        $page['parent'] = false;

                    }
                } elseif ($page['template'] == false) {
                    //     $page = get_content_by_id(10);

                    if (isset($page['parent']) and isset($page['parent'])) {
//                        $p = get_content_by_id($page['parent']);
//                        if ($p != false) {
//                            if (isset($p['template'])) {
////                                $pt = get_content_by_id($p['template']);
//                                //$page = array_merge($page, $pt);
//                                $page['parent'] = $p;
//                            } else {
//                                //   $page = array_merge($page, $p);
//                                $page['parent'] = false;
//                            }
//                        }
                    } else {
                        //      $page = get_content_by_id(10);

                        if (isset($page['template'])) {
//                            unset($page['template']);
//                            $p = get_content_by_id($page['template']);
//                            if ($p != false) {
//                                //$page = array_merge($page, $p);
//                                $page['parent'] = $p;
//                            } else {
//                                //    $page = get_content_by_id(10);
//
//                                $page['parent'] = false;
//                            }
                        }
                    }
                }

                if (isset($page['parent'])) {
                    if ($page['parent']) {
                        if (!is_array($page['parent'])) {
                            $page['parent'] = false;
                        }
//                        else{
//                            unset($page['template']);
//                         }
                    } else {
                        //   $page = get_content_by_id(10);

                        if (isset($page['parent'])) {
                            $p = get_content_by_id($page['parent']);
                            if ($p != false) {
//                                $page = array_merge($page, $p);
                                $page['parent'] = $p;
                            } else {
//                                $page = get_content_by_id(10);

                                $page['parent'] = false;
                            }
                        }
                    }
                }
            }

            if (isset($page['layout_file'])) {
                $p = $page;
                unset($p['content']);
                $params = array();
//$l= \DB::getQueryLog();
//
//dd(end($l));
                $layout = template_load('layouts/' . $page['layout_file'], $p, $params);
            } else {
                $layout = '';
            }
        }

        $apijson['template'] = false;
        $default_theme_config = \Config::get('microweber.defaults.templates');
//dd($page);
        if (isset($page)) {
            if (!isset($page['parent'])) {
                $page['parent'] = array();
            }
        } else {
            return response($layout);
        }

        //check for parent page to load template data from there
        if ($page and isset($page['parent']) and is_array($page['parent'])) {
            $apijson['parent'] = get_object_vars(json_decode(to_json($page['parent'])));
            $page = array_merge($apijson['parent'], $page);
        } else {
            if ($tool) {
                return response($layout)->header('Content-Type', 'text/html');
            } else {
                return response($layout);
            }
        }
        //check for template page to load template data from there
        $template_id = false;
//dd($page['template']);
        if (isset($page['template'])) {
            if ($page['template'] == 'inherit') {
                unset($page['template']);
            } else {
                $template_id = $page['template'];
            }
        }
//dd(CATEGORY_ID);
        if (CATEGORY_ID != false) {
            $template_id = CATEGORY_ID;
        } elseif ($template_id == 'default') {
            return response($layout)->header('Content-Type', 'text/html');
        }
//dd($page);
        if (isset($page['content'])) {
            $apijson['content'] = get_object_vars(json_decode(to_json($page['content'])));
        }

        if ($template_id != false) {
            $template = get_content_by_id($template_id);
//dd($template);
            if (isset($template['parent'])) {
                unset($template['parent']);
            }
            if (!is_array($template)) {
                $template = array();
            }
        } else {
            //no template is used so set it to false in the json response
            $apijson['template'] = false;
//dd(PAGE_ID);
            $parent = get_page_parent($id);
            if (isset($parent['template'])) {
                $template = get_content_by_id($parent['template']);
                if (!is_array($template)) {
                    $template = array();
                }
            } else {
                $template = array();
            }
        }
//dd($template);
        //merge template data with page data and overwrite
        if (isset($page) and isset($template) and is_array($page) and is_array($template)) {
            if (!is_array($apijson['parent'])) {
                $apijson['parent'] = array();
            }

//dd(get_content_by_id(10));
            //merge template data with page data and overwrite
            $page = array_merge($template, $apijson['parent'], $page);
        } else {
            if (!isset($page)) {
                $page = array();
            }
        }
//dd($page);
        //set current page id
        $apijson['id'] = PAGE_ID;
        $apijson['template'] = false;

        if (CATEGORY_ID != false) {
            $apijson['category_id'] = CATEGORY_ID;
        } else {
            if (isset($page['category_id'])) {
                $apijson['category_id'] = $page['category_id'];
            }
        }
//dd(PAGE_ID);
        //check for parent page to load template data from there
        if ($page and isset($page['parent']) and is_array($page['parent'])) {
            $apijson['parent'] = get_object_vars(json_decode(to_json($page['parent'])));
        }
//dd(CATEGORY_ID);
        //check for template page to load template data from there
        if ($template != false and is_array($template)) {
            $apijson['template'] = get_object_vars(json_decode(to_json($template)));
//dd(get_content_by_id(10));
            //merge template data with page data and overwrite
            $page = array_merge($template, $page);
        } else {
            //no template is used so set it to false in the json response
            $apijson['template'] = false;
        }
//dd(get_content_by_id(10));
        if (isset($page) and is_array($page)) {
            $apijson['page'] = get_object_vars(json_decode(to_json($page)));
        } else {
            //no template is used so set it to false in the json response
            $apijson['page'] = false;
        }

//dd($page);
        if (isset($page['template'])) {
            unset($page['template']);
        }

//$l= \DB::getQueryLog();
//
//dd(end($l));
        //now we can load the template from the layouts folder with page and template vars
        $layout = template_load('layouts/' . $default_theme_config['name'], $page, array());
//
//dd($apijson);

//dd(CATEGORY_ID);

        if ($tool) {
            return response($layout)->header('Content-Type', 'text/html');
        } else {
            return response($layout);
        }
    }