<?php namespace October\Rain\Halcyon\Processors;

use October\Rain\Parse\Ini;
use October\Rain\Support\Str;

class SectionParser
{
    const SECTION_SEPARATOR = '==';
    const ERROR_INI = '_PARSER_ERROR_INI';

    public static function render($data, $options = [])
    {
        $options = array_merge([
            'wrapCodeInPhpTags' => true,
            'isCompoundObject'  => true
        ], $options);

        if (!$options['isCompoundObject']) {
            return isset($data['content']) ? $data['content'] : '';
        }

        $iniParser = new Ini;
        $code = isset($data['code']) ? trim($data['code']) : '';
        $markup = isset($data['markup']) ? trim($data['markup']) : '';

        $trim = function (&$values) use (&$trim) {
            foreach ($values as &$value) {
                if (!is_array($value)) {
                    $value = trim($value);
                }
                else {
                    $trim($value);
                }
            }
        };

        $settings = isset($data['settings']) ? $data['settings'] : [];
        $trim($settings);

        $content = [];

        if ($settings) {
            $content[] = $iniParser->render($settings);
        }

        if ($code) {
            if ($options['wrapCodeInPhpTags']) {
                $code = preg_replace('/^\<\?php/', '', $code);
                $code = preg_replace('/^\<\?/', '', $code);
                $code = preg_replace('/\?>$/', '', $code);
                $code = trim($code, PHP_EOL);

                $content[] = '<?php'.PHP_EOL.$code.PHP_EOL.'?>';
            }
            else {
                $content[] = $code;
            }
        }

        $content[] = $markup;

        $content = trim(implode(PHP_EOL.self::SECTION_SEPARATOR.PHP_EOL, $content));

        return $content;
    }

    public static function parse($content, $options = [])
    {
        $options = array_merge([
            'isCompoundObject' => true
        ], $options);

        $result = [
            'settings' => [],
            'code'     => null,
            'markup'   => null
        ];

        if (!$options['isCompoundObject'] || !strlen($content)) {
            return $result;
        }

        $iniParser = new Ini;
        $sections = preg_split('/^'.preg_quote(self::SECTION_SEPARATOR).'\s*$/m', $content, -1);
        $count = count($sections);
        foreach ($sections as &$section) {
            $section = trim($section);
        }

        if ($count >= 3) {
            $result['settings'] = $iniParser->parse($sections[0], true) ?: [self::ERROR_INI => $sections[0]];

            $result['code'] = $sections[1];
            $result['code'] = preg_replace('/^\s*\<\?php/', '', $result['code']);
            $result['code'] = preg_replace('/^\s*\<\?/', '', $result['code']);
            $result['code'] = preg_replace('/\?\>\s*$/', '', $result['code']);
            $result['code'] = trim($result['code'], PHP_EOL);

            $result['markup'] = $sections[2];
        }
        elseif ($count == 2) {
            $result['settings'] = $iniParser->parse($sections[0], true) ?: [self::ERROR_INI => $sections[0]];
            $result['markup'] = $sections[1];
        }
        elseif ($count == 1) {
            $result['markup'] = $sections[0];
        }

        return $result;
    }

    public static function parseOffset($content)
    {
        $content = Str::normalizeEol($content);
        $sections = preg_split('/^'.preg_quote(self::SECTION_SEPARATOR).'\s*$/m', $content, -1);
        $count = count($sections);

        $result = [
            'settings' => null,
            'code'     => null,
            'markup'   => null
        ];

        if ($count >= 3) {
            $result['settings'] = self::adjustLinePosition($content);
            $result['code'] = self::calculateLinePosition($content);
            $result['markup'] = self::calculateLinePosition($content, 2);
        }
        elseif ($count == 2) {
            $result['settings'] = self::adjustLinePosition($content);
            $result['markup'] = self::calculateLinePosition($content);
        }
        elseif ($count == 1) {
            $result['markup'] = 1;
        }

        return $result;
    }

    private static function calculateLinePosition($content, $instance = 1)
    {
        $count = 0;
        $lines = explode(PHP_EOL, $content);
        foreach ($lines as $number => $line) {
            if (trim($line) == self::SECTION_SEPARATOR) {
                $count++;
            }

            if ($count == $instance) {
                return static::adjustLinePosition($content, $number);
            }
        }

        return null;
    }

    private static function adjustLinePosition($content, $startLine = -1)
    {
        $startLine++;

        $lines = array_slice(explode(PHP_EOL, $content), $startLine);
        foreach ($lines as $line) {
            $line = trim($line);

            if ($line == '') {
                $startLine++;
                continue;
            }

            if ($line == '<?php' || $line == '<?') {
                $startLine++;
                continue;
            }

            if (preg_match('/^use\s+[a-z0-9_\\\\]+;\s*$/i', $line)) {
                continue;
            }

            break;
        }

        return ++$startLine;
    }
}
