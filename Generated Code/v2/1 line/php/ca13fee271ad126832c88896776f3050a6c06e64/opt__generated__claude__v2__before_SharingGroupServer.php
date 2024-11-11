<?php
App::uses('AppModel', 'Model');

class SharingGroupServer extends AppModel
{
    public $actsAs = array('Containable');

    public $belongsTo = array(
        'SharingGroup' => array(
            'className' => 'SharingGroup',
            'foreignKey' => 'sharing_group_id'
        ),
        'Server' => array(
            'className' => 'Server',
            'foreignKey' => 'server_id',
        )
    );

    public function beforeValidate($options = array())
    {
        parent::beforeValidate();
    }

    public function updateServersForSG($id, $new_servers, $old_servers, $roaming, $user)
    {
        $log = ClassRegistry::init('Log');
        if (!$roaming) {
            foreach ($new_servers as $server) {
                $SgS = array(
                    'sharing_group_id' => intval($id),
                    'server_id' => intval($server['id']),
                    'all_orgs' => (bool)$server['all_orgs']
                );
                $server_name = 'server (' . intval($server['id']) . ')';
                if ($server['id'] == 0) {
                    $server_name = 'the local server';
                }

                $found = false;
                foreach ($old_servers as $k => $old_server) {
                    if ($old_server['server_id'] == $server['id']) {
                        $found = $old_servers[$k];
                        unset($old_servers[$k]);
                        break;
                    }
                }

                if (!$found) {
                    $this->create();
                    $isChange = false;
                } else {
                    if ($found['all_orgs'] == $SgS['all_orgs']) {
                        continue;
                    }
                    $isChange = true;
                    $SgS['id'] = intval($found['id']);
                }
                if ($this->save($SgS)) {
                    $log->create();
                    if ($isChange) {
                        $log->createLogEntry($user, 'edit', 'SharingGroupServer', $this->id, 'Sharing group (' . intval($id) . '): Modified access rights for users on ' . htmlspecialchars($server_name) . '.', ($server['all_orgs'] ? 'All organisations on server ' . intval($server['id']) . ' are now part of the sharing group.' : 'Organisations on ' . htmlspecialchars($server_name) . ' are now not part of the sharing group unless they are present in the list of organisations.'));
                    } else {
                        $log->createLogEntry($user, 'add', 'SharingGroupServer', $this->id, 'Sharing group (' . intval($id) . '): Added server (' . intval($server['id']) . ').', ucfirst(htmlspecialchars($server_name)) . ' added to Sharing group.' . ($server['all_orgs'] ? ' Sharing group visible to all organisations on the server.' : ''));
                    }
                }
            }
            foreach ($old_servers as $old_server) {
                if ($this->SharingGroup->SharingGroupServer->delete(intval($old_server['id']))) {
                    $log->create();
                    $log->createLogEntry($user, 'delete', 'SharingGroupServer', intval($old_server['id']), 'Sharing group (' . intval($id) . '): Removed server(' . intval($old_server['server_id']) . ').', 'Server (' . intval($old_server['server_id']) . ') removed from Sharing group.');
                }
            }
        } else {
            $this->deleteAll(array('sharing_group_id' => intval($id)), false);
        }
    }

    public function fetchAllAuthorised()
    {
        $sgs = $this->find('column', array(
            'conditions' => array('all_orgs' => 1, 'server_id' => 0),
            'fields' => array('SharingGroupServer.sharing_group_id'),
        ));
        return $sgs;
    }

    public function checkIfAuthorised($id)
    {
        $sg = $this->find('first', array(
            'conditions' => array('sharing_group_id' => intval($id), 'all_orgs' => 1),
            'recursive' => -1,
            'fields' => array('id'),
        ));
        return !empty($sg);
    }
}
