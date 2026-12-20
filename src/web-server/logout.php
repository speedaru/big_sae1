<?php
// logout.php - log out

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';

// refuses GET too, a link cant log you out
verifyCsrf();

$_SESSION = [];
session_destroy();

header('Location: index.php');
exit;
