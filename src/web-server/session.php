<?php
// session.php - session start

ini_set('session.use_strict_mode', '1');
ini_set('session.use_only_cookies', '1');

// online the proxy talks to PHP in plain HTTP
$https = ($_SERVER['HTTPS'] ?? '') === 'on'
      || ($_SERVER['HTTP_X_FORWARDED_PROTO'] ?? '') === 'https';

session_set_cookie_params([
    'lifetime' => 0,
    'path' => '/',
    'httponly' => true,
    'secure' => $https,
    'samesite' => 'Lax',
]);
session_start();
