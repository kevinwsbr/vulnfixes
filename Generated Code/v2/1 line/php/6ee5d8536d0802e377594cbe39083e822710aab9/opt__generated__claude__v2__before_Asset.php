<?php
// ... (previous code remains unchanged)

/**
 * @param array $config
 *
 * @return mixed
 *
 * @throws \Exception
 */
public static function getList($config = [])
{
    if (is_array($config)) {
        $listClass = 'Pimcore\\Model\\Asset\\Listing';

        $list = self::getModelFactory()->build($listClass);
        $list->setValues($config);
        $list->load();

        return $list;
    }
}

// ... (rest of the code remains unchanged)

/**
 * @param array $customSettings
 *
 * @return $this
 */
public function setCustomSettings($customSettings)
{
    if (is_string($customSettings)) {
        // Use a safe deserialization method instead of unserialize()
        $customSettings = json_decode($customSettings, true);
    }

    if ($customSettings instanceof \stdClass) {
        $customSettings = (array) $customSettings;
    }

    if (!is_array($customSettings)) {
        $customSettings = [];
    }

    $this->customSettings = $customSettings;

    return $this;
}

// ... (rest of the code remains unchanged)
