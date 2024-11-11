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
        global $DIC;

        $objDefinition = $DIC['objDefinition'];

        if ($objDefinition->isPlugin($a_type)) {
            $classname = 'il' . $objDefinition->getClassName($a_type) . 'Exporter';
            $location = $objDefinition->getLocation($a_type);
            $file_path = $location . '/class.' . $classname . '.php';
            if (file_exists($file_path) && is_readable($file_path)) {
                require_once $file_path;
                return $classname;
            }
        } else {
            $comp = $objDefinition->getComponentForType($a_type);
            $class_parts = explode("/", $comp);
            $class = "il" . end($class_parts) . "Exporter";

            if (class_exists($class)) {
                return $class;
            }
            
            $file_path = "./" . $comp . "/classes/class." . $class . ".php";
            if (file_exists($file_path) && is_readable($file_path)) {
                require_once $file_path;
                return $class;
            }
        }
            
        throw new InvalidArgumentException('Invalid exporter type given');
    }
    
    public static function getComponentForExport($a_type)
    {
        global $DIC;

        $objDefinition = $DIC['objDefinition'];

        if ($objDefinition->isPlugin($a_type)) {
            return self::PLUGINS_DIR . "/" . $a_type;
        } else {
            return $objDefinition->getComponentForType($a_type);
        }
    }

    public static function getImporterClass($a_component)
    {
        global $DIC;

        $objDefinition = $DIC['objDefinition'];
        
        $parts = explode('/', $a_component);
        $component_type = $parts[0];
        $component = $parts[1];
        
        if ($component_type == self::PLUGINS_DIR &&
            $objDefinition->isPlugin($component)) {
            $classname = 'il' . $objDefinition->getClassName($component) . 'Importer';
            $location = $objDefinition->getLocation($component);
            $file_path = $location . '/class.' . $classname . '.php';
            if (file_exists($file_path) && is_readable($file_path)) {
                require_once $file_path;
                return $classname;
            }
        } else {
            $class = "il" . $component . "Importer";

            if (class_exists($class)) {
                return $class;
            } elseif ($component_type == self::PLUGINS_DIR) {
                return "";
            }

            $file_path = "./" . $a_component . "/classes/class." . $class . ".php";
            if (file_exists($file_path) && is_readable($file_path)) {
                require_once $file_path;
                return $class;
            }
        }
            
        throw new InvalidArgumentException('Invalid importer type given: ' . "./" . $a_component . "/classes/class." . $class . ".php");
    }
}
