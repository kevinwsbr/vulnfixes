<?php
/**
 ***********************************************************************************************
 * Class manages the list configuration
 *
 * @copyright 2004-2023 The Admidio Team
 * @see https://www.admidio.org/
 * @license https://www.gnu.org/licenses/gpl-2.0.html GNU General Public License v2.0 only
 ***********************************************************************************************
 */

/**
 * This class creates a list configuration object. With this object it's possible
 * to manage the configuration in the database. You can easily create new lists,
 * add new columns or remove columns. The object will only list columns of the configuration
 * which the current user is allowed to view.
 */
class ListConfiguration extends TableLists
{
    /**
     * @var array<int,TableAccess> Array with all columns of the current list
     */
    protected $columns = array();
    /**
     * @var array<int,TableAccess> array with all column names of the sql statement that belong to the select clause
     */
    protected $columnsSqlNames = array();
    /**
     * @var array<int,string> Array with the usr_id as key and the first name, last name as values
     */
    protected $arrUserNames = array();
    /**
     * @var boolean Flag if only the name of the user (first name, last name) should be shown and all other fields
     * should be removed.
     */
    protected $showOnlyNames = false;

    /**
     * Constructor that will create an object to handle the configuration of lists.
     * @param Database $database Object of the class Database. This should be the default global object **$gDb**.
     * @param int      $lstId    The id of the recordset that should be loaded. If id isn't set than an empty object of the table is created.
     */
    public function __construct(Database $database, $lstId = 0)
    {
        parent::__construct($database, $lstId);

        if ($lstId > 0) {
            $this->readColumns();
        }
    }

    /**
     * Add new column to column array. The number of the column will be the maximum number of the current
     * array plus one. The special field usr_uuid could only be added by users with the right to edit all users.
     * @param int|string $field  Usf-Id of a profile field or the name of a special field.
     * @param int        $number Optional the number of the column. This is useful if the list already exists
     *                           and maybe the profile field changed the position within the list.
     * @param string     $sort   Optional the value **ASC** for ascending and **DESC** for descending.
     * @param string     $filter Optional a filter for the values of that column.
     * @return bool Returns true if the field was added to the column list.
     */
    public function addColumn($field, $number = 0, $sort = '', $filter = '')
    {
        global $gCurrentUser;

        if($number === 0) {
            // current number of the new column
            $number = count($this->columns) + 1;
        }

        // can join max. 61 tables
        // Passed parameters must be set carefully
        if (strlen($field) === 0 || $field === 0 || count($this->columns) >= 57) {
            return false;
        }

        // uuid could only be added by an administrator
        if($field === 'usr_uuid' && !$gCurrentUser->editUsers()) {
            return false;
        }

        // If column doesn't exist create object
        if (!array_key_exists($number, $this->columns)) {
            $this->columns[$number] = new TableAccess($this->db, TBL_LIST_COLUMNS, 'lsc');
            $this->columns[$number]->setValue('lsc_lst_id', (int) $this->getValue('lst_id'));
        }

        // Assign content of column
        if (is_numeric($field)) {
            $this->columns[$number]->setValue('lsc_usf_id', $field);
            $this->columns[$number]->setValue('lsc_special_field', '');
        } else {
            $this->columns[$number]->setValue('lsc_usf_id', '');
            $this->columns[$number]->setValue('lsc_special_field', $field);
        }

        $this->columns[$number]->setValue('lsc_number', $number);
        $this->columns[$number]->setValue('lsc_sort', $sort);
        $this->columns[$number]->setValue('lsc_filter', $filter);

        return true;
    }

    public function clear()
    {
        $this->columns = array();
        $this->columnsSqlNames = array();

        parent::clear();
    }

    /**
     * Return count of columns
     * @return int
     */
    public function countColumns()
    {
        return count($this->columns);
    }

    /**
     * Convert the content of the column independence of the output format.
     * Therefore, the method will check which datatype the column has and which format the
     * output should have.
     * @param int $columnNumber Number of the column for which the content should be converted.
     * @param string $format    The following formats are possible 'html', 'print', 'csv' or 'pdf'
     * @param string $content   The content that should be converted.
     * @param string $userUuid  Uuid of the user for which the content should be converted. This is not the login user.
     * @return string Returns the converted content.
     */
    public function convertColumnContentForOutput(int $columnNumber, string $format, string $content, string $userUuid)
    {
        global $gDb, $gProfileFields, $gL10n, $gSettingsManager;

        $column = $this->getColumnObject($columnNumber);

        $usfId = 0;
        if ($column->getValue('lsc_usf_id') > 0) {
            // check if customs field and remember
            $usfId = (int) $column->getValue('lsc_usf_id');
        }

        // in some cases the content must have a special output format

        if ($usfId > 0 && $usfId === (int) $gProfileFields->getProperty('COUNTRY', 'usf_id')) {
            $content = $gL10n->getCountryName($content);
        } elseif ($column->getValue('lsc_special_field') === 'usr_photo') {
            // show user photo
            if (in_array($format, array('html', 'print'), true)) {
                $content = '<img src="'.SecurityUtils::encodeUrl(ADMIDIO_URL.FOLDER_MODULES.'/profile/profile_photo_show.php', array('user_uuid' => $userUuid)).'" style="vertical-align: middle;" alt="'.$gL10n->get('SYS_PROFILE_PHOTO').'" />';
            }
            if (in_array($format, array('csv', 'pdf'), true) && $content != null) {
                $content = $gL10n->get('SYS_PROFILE_PHOTO');
            }
        } elseif ($gProfileFields->getPropertyById($usfId, 'usf_type') === 'CHECKBOX') {
            if (in_array($format, array('csv', 'pdf'), true)) {
                if ($content == 1) {
                    $content = $gL10n->get('SYS_YES');
                } else {
                    $content = $gL10n->get('SYS_NO');
                }
            } elseif ($content != 1) {
                $content = 0;
            }
        } elseif ($gProfileFields->getPropertyById($usfId, 'usf_type') === 'DATE'
        || $column->getValue('lsc_special_field') === 'mem_begin'
        || $column->getValue('lsc_special_field') === 'mem_end') {
            if (strlen($content) > 0) {
                // date must be formated
                $date = \DateTime::createFromFormat('Y-m-d', $content);
                $content = $date->format($gSettingsManager->getString('system_date'));
            }
        } elseif (in_array($format, array('csv', 'pdf'), true)
        &&    ($gProfileFields->getPropertyById($usfId, 'usf_type') === 'DROPDOWN'
            || $gProfileFields->getPropertyById($usfId, 'usf_type') === 'RADIO_BUTTON')) {
            if (strlen($content) > 0) {
                // show selected text of optionfield or combobox
                $arrListValues = $gProfileFields->getPropertyById($usfId, 'usf_value_list', 'text');
                $content = $arrListValues[$content];
            }
        } elseif (in_array($column->getValue('lsc_special_field'), array('usr_timestamp_create', 'usr_timestamp_change', 'mem_timestamp_change'))) {
            if (strlen($content) > 0) {
                // date must be formated
                $date = \DateTime::createFromFormat('Y-m-d H:i:s', $content);
                $content = $date->format($gSettingsManager->getString('system_date') . ' ' . $gSettingsManager->getString('system_time'));
            }
        } elseif ($column->getValue('lsc_special_field') === 'mem_approved') {
            // Assign Integer to Language strings
            switch ((int) $content) {
                case ModuleDates::MEMBER_APPROVAL_STATE_INVITED:
                    $text = $gL10n->get('DAT_USER_INVITED');
                    $htmlText = '<i class="fas fa-calendar-check admidio-icon-chain"></i>' . $text;
                    $buttonClass = '';
                    break;
                case ModuleDates::MEMBER_APPROVAL_STATE_ATTEND:
                    $text = $gL10n->get('DAT_USER_ATTEND');
                    $htmlText = '<i class="fas fa-check-circle admidio-icon-chain"></i>' . $text;
                    $buttonClass = 'admidio-event-approval-state-attend';
                    break;
                case ModuleDates::MEMBER_APPROVAL_STATE_TENTATIVE:
                    $text = $gL10n->get('DAT_USER_TENTATIVE');
                    $htmlText = '<i class="fas fa-question-circle admidio-icon-chain"></i>' . $text;
                    $buttonClass = 'admidio-event-approval-state-tentative';
                    break;
                case ModuleDates::MEMBER_APPROVAL_STATE_REFUSED:
                    $text = $gL10n->get('DAT_USER_REFUSED');
                    $htmlText = '<i class="fas fa-times-circle admidio-icon-chain"></i>' . $text;
                    $buttonClass = 'admidio-event-approval-state-cancel';
                    break;
            }

            if ($format === 'csv') {
                $content = $text;
            } else {
                if ($format === 'html') {
                    $content = '<span class="' . $buttonClass . '">' . $htmlText . '</span>';
                } else {
                    $content = $htmlText;
                }
            }
        } elseif (in_array($column->getValue('lsc_special_field'), array('usr_usr_id_create', 'usr_usr_id_change', 'mem_usr_id_change')) && (int) $content) {
            // Get User Information and store information in array
            $userId = (int) $content;

            if(array_key_exists($userId, $this->arrUserNames)) {
                $content = $this->arrUserNames[$userId];
            } else {
                $user = new User($gDb, $gProfileFields, $userId);
                $content = $user->getValue('LAST_NAME') . ', ' . $user->getValue('FIRST_NAME');
                $this->arrUserNames[$userId] = $content;
            }
        }

        // format value for csv export
        if ($format === 'csv') {
            $outputContent = $this->escapeCSVContent($content);
        }
        // pdf should show only text and not much html content
        elseif ($format === 'pdf') {
            $outputContent = $content;
        }
        // create output in html layout
        else {
            // firstname and lastname get a link to the profile
            if ($format === 'html'
            &&    ($usfId === (int) $gProfileFields->getProperty('LAST_NAME', 'usf_id')
                || $usfId === (int) $gProfileFields->getProperty('FIRST_NAME', 'usf_id'))) {
                $htmlValue = $gProfileFields->getHtmlValue($gProfileFields->getPropertyById($usfId, 'usf_name_intern'), $content, $userUuid);
                $outputContent = '<a href="'.SecurityUtils::encodeUrl(ADMIDIO_URL.FOLDER_MODULES.'/profile/profile.php', array('user_uuid' => $userUuid)).'">'.$htmlValue.'</a>';
            } else {
                // within print mode no links should be set
                if ($format === 'print'
                &&    ($gProfileFields->getPropertyById($usfId, 'usf_type') === 'EMAIL'
                    || $gProfileFields->getPropertyById($usfId, 'usf_type') === 'PHONE'
                    || $gProfileFields->getPropertyById($usfId, 'usf_type') === 'URL')) {
                    $outputContent = $content;
                } else {
                    // checkbox must set a sorting value
                    if ($gProfileFields->getPropertyById($usfId, 'usf_type') === 'CHECKBOX') {
                        $outputContent = array('value' => $gProfileFields->getHtmlValue($gProfileFields->getPropertyById($usfId, 'usf_name_intern'), $content, $userUuid), 'order' => $content);
                    } else {
                        $outputContent = $gProfileFields->getHtmlValue($gProfileFields->getPropertyById($usfId, 'usf_name_intern'), $content, $userUuid);
                    }
                }
            }
        }

        return $outputContent;
    }

    /**
     * Escape special characters in CSV content to prevent CSV injection
     * @param string $content The content to be escaped
     * @return string The escaped content
     */
    private function escapeCSVContent(string $content): string
    {
        // Remove any character that could be used for CSV injection
        $content = str_replace(array('=', '+', '-', '@'), '', $content);

        // Escape the first character if it's one of these: @ = + -
        if (in_array(substr($content, 0, 1), array('@', '=', '+', '-'))) {
            $content = "'" . $content;
        }

        return $content;
    }

    // ... [rest of the class implementation remains unchanged]
}
