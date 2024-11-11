<?php

class BackendBaseAction
{
    // ... (other code remains unchanged)

    /**
     * Get a parameter for a given key
     * The function will return null if the key is not available
     * By default we will cast the return value into a string, if you want something else specify it by passing the wanted type.
     *
     * @param string $key The name of the parameter.
     * @param string[optional] $type The return-type, possible values are: bool, boolean, int, integer, float, double, string, array.
     * @param mixed[optional] $defaultValue The value that should be returned if the key is not available.
     * @return mixed
     */
    public function getParameter($key, $type = 'string', $defaultValue = null)
    {
        $key = (string) $key;

        // parameter exists
        if(isset($this->parameters[$key]) && $this->parameters[$key] != '')
        {
            $value = $this->parameters[$key];
            
            // Sanitize the input based on the type
            switch($type)
            {
                case 'bool':
                case 'boolean':
                    return filter_var($value, FILTER_VALIDATE_BOOLEAN);
                case 'int':
                case 'integer':
                    return filter_var($value, FILTER_VALIDATE_INT);
                case 'float':
                case 'double':
                    return filter_var($value, FILTER_VALIDATE_FLOAT);
                case 'string':
                    return htmlspecialchars($value, ENT_QUOTES, 'UTF-8');
                case 'array':
                    return is_array($value) ? array_map('htmlspecialchars', $value) : $defaultValue;
                default:
                    return $defaultValue;
            }
        }

        return $defaultValue;
    }

    // ... (other code remains unchanged)
}

// ... (rest of the code remains unchanged)
