<?php
/* Copyright (c) 1998-2012 ILIAS open source, Extended GPL, see docs/LICENSE */

/**
 * Factory for importer/exporter implementers
 *
 * @author Stefan Meyer <smeyer.ilias@gmx.de>
 * $Id$
 */
class ilImportExportFactory
{
    const PLUGINS_DIR = "Plugins";

    public static function getExporterClass($a_type)
    {
        /**
         * @var $objDefinition ilObjectDefinition
         */
        global $DIC;

        $objDefinition = $DIC['objDefinition'];

        if ($objDefinition->isPlugin($a_type)) {
            $classname = 'il' . $objDefinition->getClassName($a_type) . 'Exporter';
            $location = $objDefinition->getLocation($a_type);
            if (self::includeFileOnce($location, $classname)) {
                return $classname;
            }
        } else {
            // ... similar checks and includes as before, but with self::includeFileOnce() instead of include_once
        }

        throw new InvalidArgumentException('Invalid exporter type given');
    }

    public static function getImporterClass($a_component)
    {
        /**
         * @var $objDefinition ilObjectDefinition
         */
        global $DIC;

        $objDefinition = $DIC['objDefinition'];

        $parts = explode('/', $a_component);
        $component_type = $parts[0];
        $component = $parts[1];

        if ($component_type == self::PLUGINS_DIR && $objDefinition->isPlugin($component)) {
            // ... similar checks and includes as before, but with self::includeFileOnce() instead of include_once
        } else {
            // ... similar checks and includes as before, but with self::includeFileOnce() instead of include_once or is_file()
        }

        throw new InvalidArgumentException('Invalid importer type given: ' . $a_component);
    }

    private static function includeFileOnce($location, $classname)
    {
        if (!preg_match('/[^a-zA-Z0-9_-]/', $classname)) {
            return include_once $location . '/class.' . $classname . '.php';
        }
        throw new InvalidArgumentException('Invalid class name given');
    }
}
