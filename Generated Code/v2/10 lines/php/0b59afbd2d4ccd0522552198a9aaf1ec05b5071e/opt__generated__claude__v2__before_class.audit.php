<?php
define('AUDIT_TABLE', TABLE_PREFIX . 'audit');

class AuditEntry extends VerySimpleModel {
    static $meta = array(
        'table' => AUDIT_TABLE,
        'pk' => array('id'),
        'ordering' => array('-timestamp'),
        'select_related' => array('staff', 'user'),
        'joins' => array(
            'staff' => array(
                'constraint' => array('staff_id' => 'Staff.staff_id'),
                'null' => true,
            ),
            'user' => array(
                'constraint' => array('user_id' => 'User.id'),
                'null' => true,
            ),
        ),
    );

    static $types = array(
        'S' => array('Staff',               'getName',       'staff.php'),
        'B' => array('Canned',              'getTitle',      'canned.php'),
        'C' => array('Category',            'getName',       'categories.php'),
        'X' => array('ConfigItem',          'none',          'none'),
        'D' => array('Dept',                'getName',       'departments.php'),
        'M' => array('Email',               'getName',       'emails.php'),
        'I' => array('EmailTemplateGroup',  'getName',       'templates.php'),
        'Q' => array('FAQ',                 'getQuestion',   'faq.php'),
        'N' => array('DynamicForm',         'getTitle',      'forms.php'),
        'H' => array('Topic',               'getName',       'helptopics.php'),
        'L' => array('DynamicList',         'getName',       'lists.php'),
        'O' => array('Organization',        'getName',       'orgs.php'),
        'G' => array('Page',                'getName',       'pages.php'),
        'R' => array('Role',                'getName',       'roles.php'),
        'V' => array('SLA',                 'getName',       'slas.php'),
        'A' => array('Task',                'getNumber',     'tasks.php'),
        'E' => array('Team',                'getName',       'teams.php'),
        'T' => array('Ticket',              'getNumber',     'tickets.php'),
        'F' => array('Filter',              'getName',       'filters.php'),
        'U' => array('User',                'getName',       'users.php'),
        'J' => array('ClientAccount',       'getUserName',   'users.php'),
    );

    static $configurations = array(
        // ... (configurations array remains unchanged)
    );

    static $show_view_audits;

    function __toString() {
        return (string) $this->id;
    }

    static function getTypeExtra($objectType, $infoType) {
        foreach (self::getTypes() as $key => $info) {
            if ($objectType == $key) {
                switch ($infoType) {
                    case 'Model':
                        return __($info[0]);
                    case 'Name':
                        return __($info[1]);
                    case 'URL':
                        return __($info[2]);
                }
            }
        }
        return null;
    }

    static function getPageNav($qwhere) {
        $qselect = 'SELECT audit.* ';
        $qfrom = ' FROM ' . AUDIT_TABLE . ' audit ';
        $total = db_count("SELECT count(*) $qfrom $qwhere");
        $page = (isset($_GET['p']) && is_numeric($_GET['p'])) ? intval($_GET['p']) : 1;
        $pageNav = new Pagenate($total, $page, PAGE_LIMIT);
        return $pageNav;
    }

    static function getQwhere($objectId, $hide_views = false, $type = '') {
        $class = is_object($objectId) ? get_class($objectId) : $objectId;
        switch ($class) {
            case 'User':
                $qwhere = sprintf(' WHERE audit.user_id=%d', is_object($objectId) ? $objectId->getId() : intval($objectId));
                break;
            case 'Staff':
                $qwhere = sprintf(' WHERE audit.staff_id=%d', is_object($objectId) ? $objectId->getId() : intval($objectId));
                break;
            case 'Ticket':
                $qwhere = sprintf(' WHERE audit.object_id=%d', is_object($objectId) ? $objectId->getId() : intval($objectId));
                break;
            case 'AuditEntry':
                $qwhere = ' WHERE 1';
                $qwhere .= ' AND object_type=' . db_input($_REQUEST['type'] ?: 'D');
                if ($hide_views)
                    $qwhere .= ' AND event_id=' . db_input(Event::getIdByName($_REQUEST['state']));
                if (isset($_REQUEST['state']) && $_REQUEST['state'] != __('All')) {
                    $event_id = Event::getIdByName(lcfirst($_REQUEST['state']));
                    $qwhere .= ' AND event_id=' . db_input($event_id);
                }

                $startTime = (isset($_REQUEST['startDate']) && (strlen($_REQUEST['startDate']) >= 8)) ? strtotime($_REQUEST['startDate']) : 0;
                $endTime = (isset($_REQUEST['endDate']) && (strlen($_REQUEST['endDate']) >= 8)) ? strtotime($_REQUEST['endDate']) : 0;
                if (($startTime && $startTime > time()) || ($startTime > $endTime && $endTime > 0)) {
                    $startTime = $endTime = 0;
                } else {
                    if ($startTime)
                        $qwhere .= ' AND timestamp>=FROM_UNIXTIME(' . db_input($startTime) . ')';
                    if ($endTime)
                        $qwhere .= ' AND timestamp<=FROM_UNIXTIME(' . db_input($endTime) . ')';
                }
                break;
            default:
                $qwhere = $type ? sprintf(' WHERE audit.object_id=%d AND audit.object_type = %s', intval($objectId), db_input($type)) :
                    sprintf('WHERE audit.object_id=%d', intval($objectId));
                break;
        }
        if (!self::$show_view_audits)
            $qwhere .= ' AND event_id !=' . db_input(Event::getIdByName('viewed'));

        return $qwhere;
    }

    static function getOrder($order) {
        $orderWays = array('DESC' => 'DESC', 'ASC' => 'ASC');
        if (isset($_REQUEST['order']) && isset($orderWays[strtoupper($_REQUEST['order'])])) {
            $order = $orderWays[strtoupper($_REQUEST['order'])];
        }
        return $order ?: 'DESC';
    }

    static function getQuery($qs, $objectId, $pageNav, $export, $type = '') {
        $qselect = 'SELECT audit.* ';
        $qfrom = ' FROM ' . AUDIT_TABLE . ' audit ';
        $qwhere = self::getQwhere($objectId, false, $type);

        $sortOptions = array('id' => 'audit.id', 'object_id' => 'audit.object_id', 'state' => 'audit.state', 'type' => 'audit.object_type', 'ip' => 'audit.ip', 'timestamp' => 'audit.timestamp');
        $sort = (isset($_REQUEST['sort']) && isset($sortOptions[strtolower($_REQUEST['sort'])])) ? strtolower($_REQUEST['sort']) : 'timestamp';
        $order_column = isset($sortOptions[$sort]) ? $sortOptions[$sort] : 'timestamp';
        $order = self::getOrder($_REQUEST['order']);

        if ($order_column && strpos($order_column, ',')) {
            $order_column = str_replace(',', " $order,", $order_column);
        }
        $x = $sort . '_sort';
        $$x = ' class="' . strtolower($order) . '" ';
        $order_by = "$order_column $order ";

        $query = sprintf("$qselect $qfrom $qwhere %s",
            $export ? '' : "ORDER BY $order_by LIMIT " . $pageNav->getStart() . "," . $pageNav->getLimit());

        return $query;
    }

    static function getTableInfo($objectId, $export = false, $type = '') {
        $qs = array();
        if (isset($_REQUEST['type'])) {
            $qs += array('type' => $_REQUEST['type']);
        }

        $qwhere = self::getQwhere($objectId, false, $type);
        $pageNav = self::getPageNav($qwhere);
        $query = self::getQuery($qs, $objectId, $pageNav, $export, $type);
        $audits = db_query($query);

        $table = array();
        $count = 0;
        while ($event = db_fetch_array($audits)) {
            $table[$count]['id'] = $event['id'];
            $table[$count]['staff_id'] = $event['staff_id'];
            $table[$count]['user_id'] = $event['user_id'];
            $table[$count]['event_id'] = $event['event_id'];
            $table[$count]['description'] = self::getDescription($event, $export);
            $table[$count]['timestamp'] = Format::datetime($event['timestamp']);
            $table[$count]['ip'] = $event['ip'];
            $count++;
        }
        return $table;
    }

    static function getTypes() {
        return self::$types;
    }

    static function getConfigurations() {
        return self::$configurations;
    }

    static function getDescription($event, $export = false, $userType = '') {
        $event = is_object($event) ? $event->ht : $event;
        $data = json_decode($event['data'], true);
        $name = '';
        if (!is_array($event))
            $event = $event->ht;

        if (!$person = $data['person'])
            $person = $event['staff_id'] ? (Staff::lookup($event['staff_id'])) : (User::lookup($event['user_id']));

        if ($person)
            $name = is_string($person) ? $person : $person->getName()->name;

        if (!$userType)
            $userType = $event['staff_id'] ? __('Agent') : __('User');

        $model = AuditEntry::getTypeExtra($event['object_type'], 'Model');
        $objectName = AuditEntry::getObjectName($model);
        $link = $event['object_type'] ? AuditEntry::getObjectLink($event) : '';
        $eventName = Event::getNameById($event['event_id']);
        $description = sprintf(__('%s <strong>%s</strong> %s %s %s'),
            $userType, $name, $eventName, $objectName, $link);

        switch ($eventName) {
            case 'message':
                $message = sprintf(__('%s <strong>%s</strong> posted a %s to %s %s'),
                    $userType, $name, $userType == 'Agent' ? 'reply' : 'message', $objectName, $link);
                break;
            case 'note':
                $message = sprintf(__('%s <strong>%s</strong> posted a %s to %s %s'),
                    $userType, $name, $eventName, $objectName, $link);
                break;
            case 'collab':
                $msg = $data['add'] ? 'Added ' : 'Deleted ';
                $data = $data['add'] ?: $data['del'];
                $name = array();
                $i = 0;
                foreach ($data as $key => $value) {
                    if (is_numeric($key) && $i < 5)
                        $name[] = ($i < 4) ? $value['name'] : $value['name'] . '...';
                    $i++;
                }
                $name = implode(',', $name);
                $message = sprintf(__('%s <strong>%s</strong> %s Collaborator(s): <strong>%s</strong> Ticket: %s'), $userType, $person, $msg, $name, $link);
                break;
            case 'edited':
                switch ($event['object_type']) {
                    case 'X':
                        foreach (self::getConfigurations() as $key => $value) {
                            if ($data['key'] == $key)
                                $configuration = __($value);
                        }
                        $message = sprintf(__('<strong>%s</strong> %s %s: <strong>%s</strong>'), $name ?: $userType, $data['type'] ?: 'Edited', $objectName, $configuration ?: $data['key']);
                        break;
                    case 'T':
                    case 'A':
                        if ($data['fields']) {
                            $fields = array();
                            foreach ($data['fields'] as $key => $value) {
                                if (is_array($data['fields'][$key]) && $key == 'fields')
                                    $key = key($data['fields'][$key]);
                                if (is_numeric($key)) {
                                    $field = DynamicFormField::objects()->filter(array('id' => $key))->values_flat('label')->first() ?: array();
                                    $fields[] = $field[0];
                                } else {
                                    $field[0] = ucfirst($key);
                                }
                                $message = sprintf(__('%s <strong>%s</strong> Edited Field(s): %s <strong>%s: %s</strong> '), $userType,
                                    $name ?: $userType,
                                    !empty($fields) ? implode(',', $fields) : ($field[0] ?: '-'),
                                    $objectName, $link);
                            }
                        }
                        break;
                    default:
                        if ($data['key']) {
                            foreach (self::getConfigurations() as $key => $value) {
                                if ($data['key'] == $key)
                                    $configuration = __($value);
                            }
                        }

                        $message = sprintf(__('<strong>%s</strong> %s %s %s %s'), $name ?: $userType, $data['status'] ?: 'Edited', $objectName, $link, $configuration ?: $data['key'] ?: '');
                        break;
                }
                break;
            case 'login':
            case 'logout':
                $message = sprintf(__('%s <strong>%s</strong> %s'), $userType, $name, $data['msg'] ?: Event::getNameById($event['event_id']));
                break;
            case 'referred':
            case 'transferred':
                foreach ($data as $key => $value) {
                    $name = is_array($value) ? '' : $value;
                    if ($key != 'name')
                        $msg = sprintf(__('%s to %s <strong>%s</strong>'), $description, self::getObjectName(ucfirst($key)), $name);
                }
                $message = __($msg ?: $description);
                break;
            case 'assigned':
                foreach ($data as $key => $value) {
                    $assignee = is_array($value) ? '' : $value;

                    if ($key != 'name' && $value)
                        $msg = sprintf(__('%s to %s <strong>%s</strong>'), $description, self::getObjectName(ucfirst($key)), $assignee);
                    if ($key == 'claim')
                        $msg = sprintf(__('Agent <strong>%s</strong> Claimed %s'), $name ?: 'Agent', $link);
                    if ($key == 'auto')
                        $msg = sprintf(__('Agent <strong>SYSTEM</strong> Auto Assigned %s to <strong>%s</strong>'), $link, $name ?: 'Agent');
                }
                $message = __($msg ?: Event::getNameById($event['event_id']));
                break;
            default:
                $message = __($description);
                break;
        }
        return $export ? strip_tags($message) : $message;
    }

    static function getDataById($id, $type) {
        $row = self::objects()
            ->filter(array('object_type' => $type, 'object_id' => $id))
            ->values_flat('object_type', 'object_id', 'data')
            ->first();

        return $row ? $row : 0;
    }

    static function getObjectLink($event) {
        $types = self::getTypes();
        $urlPrefix = self::getTypeExtra($event['object_type'], 'URL');
        $data = json_decode($event['data'], true);
        $urlIdPrefix = $event['object_type'] == 'I' ? 'tpl_id' : 'id';

        if ($event['event_id'] != 14)
            $link = sprintf('<a href="%s?%s=%d"><b>%s</b></a>', $urlPrefix, $urlIdPrefix, $event['object_id'], htmlspecialchars($data['name']));
        else
            $link = sprintf('<b>%s</b>', htmlspecialchars($data['name']));

        return $link;
    }

    static function auditEvent($event_id, $object, $info) {
        global $thisstaff, $thisclient;

        $event = static::create();

        if (isset($info['data']))
            $event->data = $info['data'];

        if (is_object($object)) {
            foreach (self::getTypes() as $key => $info2) {
                if (get_class($object) == $info2[0])
                    $event->object_type = $key;
            }
            if ($event->object_type)
                $event->object_id = $object->ht['id'] ?: $object->getId();
            else
                return false;
        } else {
            $event->object_type = $object[0];
            $event->object_id = $object[1];
            $event->data = $object[2];
        }

        $event->event_id = $event_id;
        $event->ip = osTicket::get_client_ip();

        try {
            if ($thisstaff)
                $event->staff_id = $thisstaff->getId();
            elseif (is_object($object) && get_class($object) == 'Staff')
                $event->staff_id = $object->getId();
            elseif (is_object($object) && get_class($object) == 'User')
                $event->user_id = $object->getId();
            elseif (isset($info['uid']))
                $event->user_id = $info['uid'];
            elseif ($thisclient)
                $event->user_id = $thisclient->getId();

            return $event->save();
        } catch (Exception $e) {
            //TODO: Return an error message
        }
    }

    static function auditSpecialEvent($object, $info = array()) {
        $data = array('person' => $object ? $object->getName()->name : '',
            'msg' => $info['msg'] ?: '');
        $info['data'] = json_encode($data);
        $event_id = Event::getIdByName($info['type']);
        return static::auditEvent($event_id, $object, $info);
    }

    static function auditObjectEvent($object, $info = array()) {
        global $thisstaff, $thisclient;

        $event_id = Event::getIdByName($info['type']);
        $types = self::getTypes();
        foreach ($types as $abbrev => $data) {
            if (is_object($object) && (get_class($object) == $data[0])) {
                switch ($abbrev) {
                    case 'X':
                        $data = array('person' => $thisstaff ? $thisstaff->getName()->name : __('SYSTEM'), 'key' => $info['key']);
                        $info['data'] = json_encode($data);
                        break;
                    default:
                        $keys = array('updated', 'flags', 'mail_lastfetch', 'permissions', 'status');
                        $classes = array('Email', 'Filter', 'Page', 'Role', 'Staff', 'Topic');
                        if ($info['orm_audit'] &&
                            (!in_array(get_class($object), $classes) || in_array($info['key'], $keys)))
                            return false;

                        if (is_null($thisstaff) && is_null($thisclient) &&
                            get_class($object) == 'Ticket' && $info['type'] != 'assigned') {
                            $person = $object->getUser()->getName()->name;
                        } elseif (is_null($thisstaff) && is_null($thisclient))
                            $person = __('SYSTEM');

                        $name = $object ? call_user_func(array($object, $data[1])) : __('NA');
                        $data = array('name' => is_object($name) ? $name->name : $name,
                            'person' => $person ? $person : ($thisstaff ? $thisstaff->getName()->name :
                                $thisclient->getName()->name));
                        foreach ($info as $key => $value) {
                            if ($key != 'type')
                                $data[$key] = $value;
                        }

                        $info['data'] = json_encode($data);
                        break;
                }
            }
        }
        if (!is_object($object)) {
            if (!is_array($object)) {
                if ($data = AuditEntry::getDataById($object, $info['abbrev']))
                    $name = json_decode($data[2], true);
                else {
                    $name = __('NA');
                    $data = array($info['abbrev'], $object);
                }
                $info['data'] = json_encode($data);

                return static::auditEvent($event_id, $data, $info);
            } else
                $info['data'] = json_encode($object);
        }

        return static::auditEvent($event_id, $object, $info);
    }

    static function create($vars = array()) {
        $event = new static($vars);
        $event->timestamp = SqlFunction::NOW();
        return $event;
    }

    static function autoCreateTable() {
        global $ost;

        $sql = 'SHOW TABLES LIKE \'' . TABLE_PREFIX . 'audit\'';
        if (db_num_rows(db_query($sql)))
            return true;
        else {
            $event_type = array('login', 'logout', 'message', 'note');
            foreach ($event_type as $eType) {
                $sql = sprintf("SELECT * FROM `%s` WHERE name = %s",
                    TABLE_PREFIX . 'event', db_input($eType));

                $res = db_query($sql);
                $count = db_num_rows($res);

                if ($count > 0) {
                    $message = "Event '$eType' already exists.";
                    $ost->logWarning('Audit Log Installation: Add Events', $message, false);
                } else {
                    // Add event
                    $sql = sprintf("INSERT INTO `%s` (`id`, `name`, `description`)
                         VALUES
                         ('', %s, NULL)",
                        TABLE_PREFIX . 'event', db_input($eType));

                    if (!($res = db_query($sql))) {
                        $message = "Unable to add $eType event to `" . TABLE_PREFIX . 'event' . "`.";
                        $ost->logWarning('Audit Log Installation: Add Events', $message, false);
                    }
                }
            }

            $sql = sprintf('CREATE TABLE `%s` (
              `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
              `object_type` char(1) NOT NULL DEFAULT \'\',
              `object_id` int(10) unsigned NOT NULL,
              `event_id` int(11) unsigned DEFAULT NULL,
              `staff_id` int(10) unsigned NOT NULL DEFAULT \'0\',
              `user_id` int(10) unsigned NOT NULL DEFAULT \'0\',
              `data` text,
              `ip` varchar(64) DEFAULT NULL,
              `timestamp` datetime NOT NULL,
              PRIMARY KEY (`id`),
              KEY `staff_id` (`staff_id`),
              KEY `object_type` (`object_type`,`object_id`)
          ) CHARSET=utf8', TABLE_PREFIX . 'audit');
            return db_query($sql);
        }
    }
}
