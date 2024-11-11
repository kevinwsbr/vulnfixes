$stmt = $tree->getNodeData(ROOT_FOLDER_ID);
$stmt->bindParam(':id', ROOT_FOLDER_ID, PDO::PARAM_INT);
$nd  = $stmt->fetch();
