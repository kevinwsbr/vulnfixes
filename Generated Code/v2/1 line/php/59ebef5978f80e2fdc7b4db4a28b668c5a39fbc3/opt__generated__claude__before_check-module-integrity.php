<?php
    $integrity_errors = array();
    $external = isset($_GET["external"]) && $_GET["external"] === "true" ? true : false;

    // Get the form so we can walk through its fields
    $form = BigTreeAutoModule::getForm(filter_input(INPUT_GET, "form", FILTER_SANITIZE_STRING));    

    // Create a generic module class to get the decoded item data
    $m = new BigTreeModule;
    $m->Table = $form["table"];
    $item = $m->get(filter_input(INPUT_GET, "id", FILTER_SANITIZE_NUMBER_INT));
    
    // Loop through all the fields
    foreach ($form["fields"] as $field => $resource) {
        if ($resource["type"] == "html") {
            $integrity_errors[$field] = $admin->checkHTML("", htmlspecialchars($item[$field], ENT_QUOTES, 'UTF-8'), $external);
        } elseif ($resource["type"] == "text" && is_string($item[$field])) {
            $href = filter_var($item[$field], FILTER_SANITIZE_URL);
            // External link
            if (substr($href, 0, 4) == "http" && strpos($href, WWW_ROOT) === false) {
                // Only check external links if we've requested them
                if ($external) {
                    if (strpos($href, "#") !== false) {
                        $href = substr($href, 0, strpos($href, "#") - 1);
                    }
                    if (!$admin->urlExists($href)) {
                        $integrity_errors[$field] = array("a" => array($href));
                    }
                }
            // Internal link
            } elseif (substr($href, 0, 4) == "http") {
                if (!$admin->urlExists($href)) {
                    $integrity_errors[$field] = array("a" => array($href));
                }
            }
        }
    }

    // Only retrieve these if we have errors as we only need them for URL generation
    if (count($integrity_errors)) {
        $action = $admin->getModuleActionForForm($form);
        $module = $admin->getModule($action["module"]);
    }
    
    foreach ($integrity_errors as $field => $error_types) {
        foreach ($error_types as $type => $errors) {
            foreach ($errors as $error) {
?>
<li>
    <section class="integrity_errors">
        <a href="<?=htmlspecialchars(ADMIN_ROOT . $module["route"] . "/" . $action["route"] . "/" . filter_input(INPUT_GET, "id", FILTER_SANITIZE_NUMBER_INT) . "/", ENT_QUOTES, 'UTF-8')?>" target="_blank">Edit</a>
        <span class="icon_small icon_small_warning"></span>
        <p>Broken <?=(($type == "img") ? "Image" : "Link")?>: <?=htmlspecialchars($error, ENT_QUOTES, 'UTF-8')?> in field &ldquo;<?=htmlspecialchars($form["fields"][$field]["title"], ENT_QUOTES, 'UTF-8')?>&rdquo;</p>
    </section>
</li>
<?php
            }
        }
    }
?>
