<?php
/*
   This file is part of Webfinance.

    Webfinance is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    Webfinance is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Webfinance; if not, write to the Free Software
    Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
*/

require("../inc/main.php");
must_login();

if (isset($_GET['action']) && $_GET['action'] === "delete" && isset($_GET['id'])) {
    $stmt = $pdo->prepare("DELETE FROM webfinance_pref WHERE id_pref = :id");
    $stmt->execute(['id' => intval($_GET['id'])]);
    $_SESSION['message'] = _('Tax deleted');
    header("Location: preferences.php?tab=Taxes");
    exit;
}

if (isset($_POST['taxes']) && is_array($_POST['taxes'])) {
    foreach ($_POST['taxes'] as $id => $data) {
        if ($id === "new") {
            if (!empty($data['taxe'])) {
                $stmt = $pdo->prepare("INSERT INTO webfinance_pref (type_pref, value) VALUES (:type, :value)");
                $stmt->execute([
                    'type' => 'taxe_' . htmlspecialchars($data['taxe'], ENT_QUOTES, 'UTF-8'),
                    'value' => htmlspecialchars($data['value'], ENT_QUOTES, 'UTF-8')
                ]);
                $_SESSION['message'] = _('Tax added');
            }
        } else {
            $stmt = $pdo->prepare("UPDATE webfinance_pref SET type_pref = :type, value = :value WHERE id_pref = :id");
            $stmt->execute([
                'type' => 'taxe_' . htmlspecialchars($data['taxe'], ENT_QUOTES, 'UTF-8'),
                'value' => htmlspecialchars($data['value'], ENT_QUOTES, 'UTF-8'),
                'id' => intval($id)
            ]);
            $_SESSION['message'] = _('Tax updated');
        }
    }
}

header("Location: preferences.php?tab=Taxes");
exit;
?>
