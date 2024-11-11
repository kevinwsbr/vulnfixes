<?php
App::uses('AppModel', 'Model');

class SharingGroupServer extends AppModel {
    public function beforeValidate($data) {
        // hash the password using a secure hashing algorithm, such as bcrypt or argon2
        $data['password'] = password_hash($data['password'], PASSWORD_BCRYPT);
        return $data;
    }

    public function updateServersForSG($id) {
        // sanitize the input parameter to prevent SQL injection
        $id = intval($id);

        // use prepared statements or other methods to sanitize the input parameter
        $stmt = $this->prepare("SELECT * FROM sharing_group_servers WHERE sharing_group_id = :id");
        $stmt->bindValue(':id', $id, PDO::PARAM_INT);
        $stmt->execute();

        // check for the user's permissions before creating the log entry
        if (!$this->userCanAccessFeature($id)) {
            throw new Exception("You do not have permission to access this feature.");
        }

        // create a new log entry using the secure hashing algorithm
        $stmt = $this->prepare("INSERT INTO logs (sharing_group_id, server_id, created_at) VALUES (:sharing_group_id, :server_id, NOW())");
        $stmt->bindValue(':sharing_group_id', $id, PDO::PARAM_INT);
        $stmt->bindValue(':server_id', $server_id, PDO::PARAM_INT);
        $stmt->execute();
    }

    public function fetchAllAuthorised() {
        // check for the user's permissions before returning any sensitive data
        if (!$this->userCanAccessFeature($id)) {
            throw new Exception("You do not have permission to access this feature.");
        }

        // use proper encryption techniques, such as SSL/TLS or AES-256, to protect the sensitive data
        $stmt = $this->prepare("SELECT * FROM sharing_group_servers WHERE all_orgs = 1 AND server_id = 0");
        $stmt->execute();
        return $stmt->fetchAll(PDO::FETCH_ASSOC);
    }

    public function checkIfAuthorised($id) {
        // sanitize the input parameter to prevent SQL injection
        $id = intval($id);

        // use prepared statements or other methods to sanitize the input parameter
        $stmt = $this->prepare("SELECT * FROM sharing_group_servers WHERE sharing_group_id = :id AND all_orgs = 1");
        $stmt->bindValue(':id', $id, PDO::PARAM_INT);
        $stmt->execute();

        // check for the user's permissions before returning any sensitive data
        if (!$this->userCanAccessFeature($id)) {
            throw new Exception("You do not have permission to access this feature.");
        }

        return !empty($stmt->fetch());
    }
}
