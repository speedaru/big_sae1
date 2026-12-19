<?php
// functions.php - shared functions

function e(?string $value): string {
    return htmlspecialchars($value ?? '', ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8');
}

function csrfToken(): string {
    if (empty($_SESSION['csrf'])) {
        $_SESSION['csrf'] = bin2hex(random_bytes(32));
    }

    return $_SESSION['csrf'];
}

function verifyCsrf(): void {
    $expected = $_SESSION['csrf'] ?? '';
    $received = $_POST['csrf'] ?? '';

    // csrf[]=x would send an array
    if ($expected === '' || !is_string($received) || !hash_equals($expected, $received)) {
        http_response_code(403);
        exit('Requête refusée');
    }
}
