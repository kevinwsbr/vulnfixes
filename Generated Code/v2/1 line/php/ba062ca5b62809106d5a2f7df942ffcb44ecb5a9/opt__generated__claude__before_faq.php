<?php
include_once('./_common.php');

if (!isset($g5['faq_table']) || !isset($g5['faq_master_table'])) {
    die('<meta charset="utf-8">관리자 모드에서 게시판관리->FAQ관리를 먼저 확인해 주세요.');
}

$faq_master_list = array();
$sql = "SELECT * FROM " . $g5['faq_master_table'] . " ORDER BY fm_order, fm_id";
$result = sql_query($sql);
while ($row = sql_fetch_array($result)) {
    $key = $row['fm_id'];
    if (!isset($fm_id)) $fm_id = $key;
    $faq_master_list[$key] = $row;
}

if (isset($fm_id) && $fm_id) {
    $qstr .= '&amp;fm_id=' . urlencode($fm_id);
}

$fm = isset($faq_master_list[$fm_id]) ? $faq_master_list[$fm_id] : null;
if (!$fm || !$fm['fm_id']) {
    alert('등록된 내용이 없습니다.');
}

$g5['title'] = htmlspecialchars($fm['fm_subject'], ENT_QUOTES, 'UTF-8');

$skin_file = $faq_skin_path . '/list.skin.php';

include_once('./_head.php');

if (is_file($skin_file)) {
    $admin_href = '';
    $himg_src = '';
    $timg_src = '';
    if ($is_admin) {
        $admin_href = G5_ADMIN_URL . '/faqmasterform.php?w=u&amp;fm_id=' . urlencode($fm_id);
    }

    if (!G5_IS_MOBILE) {
        $himg = G5_DATA_PATH . '/faq/' . $fm_id . '_h';
        if (is_file($himg)) {
            $himg_src = G5_DATA_URL . '/faq/' . $fm_id . '_h';
        }

        $timg = G5_DATA_PATH . '/faq/' . $fm_id . '_t';
        if (is_file($timg)) {
            $timg_src = G5_DATA_URL . '/faq/' . $fm_id . '_t';
        }
    }

    $category_href = G5_BBS_URL . '/faq.php';
    $category_stx = '';
    $faq_list = array();

    $stx = isset($_GET['stx']) ? trim($_GET['stx']) : '';
    $sql_search = '';

    if ($stx) {
        $sql_search = " AND (INSTR(fa_subject, ?) > 0 OR INSTR(fa_content, ?) > 0)";
    }

    $page = isset($_GET['page']) ? (int)$_GET['page'] : 1;
    if ($page < 1) {
        $page = 1;
    }

    $page_rows = G5_IS_MOBILE ? $config['cf_mobile_page_rows'] : $config['cf_page_rows'];

    $sql = "SELECT COUNT(*) AS cnt FROM " . $g5['faq_table'] . " WHERE fm_id = ?";
    $stmt = sql_query_securely($sql, array($fm_id));
    $total = $stmt->fetch();
    $total_count = $total['cnt'];

    $total_page = ceil($total_count / $page_rows);
    $from_record = ($page - 1) * $page_rows;

    $sql = "SELECT * FROM " . $g5['faq_table'] . " WHERE fm_id = ?";
    $sql .= $sql_search;
    $sql .= " ORDER BY fa_order, fa_id LIMIT ?, ?";

    $params = array($fm_id);
    if ($stx) {
        $params[] = $stx;
        $params[] = $stx;
    }
    $params[] = $from_record;
    $params[] = $page_rows;

    $stmt = sql_query_securely($sql, $params);
    while ($row = $stmt->fetch()) {
        $faq_list[] = $row;
        if ($stx) {
            $faq_list[count($faq_list) - 1]['fa_subject'] = search_font($stx, conv_content($row['fa_subject'], 1));
            $faq_list[count($faq_list) - 1]['fa_content'] = search_font($stx, conv_content($row['fa_content'], 1));
        }
    }
    include_once($skin_file);
} else {
    echo '<p>' . htmlspecialchars(str_replace(G5_PATH . '/', '', $skin_file), ENT_QUOTES, 'UTF-8') . '이 존재하지 않습니다.</p>';
}

include_once('./_tail.php');
