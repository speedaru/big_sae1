<?php
// functions.php - shared functions

const CSRF_TOKEN_BYTES = 32;

// for footer and privacy page
const AUTHOR_NAME = 'Iegor TAFTAI';
const CONTACT_EMAIL = 'iegor.taftai@edu.univ-eiffel.fr';

function e(?string $value): string {
    return htmlspecialchars($value ?? '', ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8');
}

function csrfToken(): string {
    if (empty($_SESSION['csrf'])) {
        $_SESSION['csrf'] = bin2hex(random_bytes(CSRF_TOKEN_BYTES));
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

function postString(string $key): string {
    $value = $_POST[$key] ?? '';
    return is_string($value) ? $value : '';
}

function getString(string $key): string {
    $value = $_GET[$key] ?? '';
    return is_string($value) ? $value : '';
}

function requireLogin(): void {
    if (!isset($_SESSION['playerId'])) {
        header('Location: login.php');
        exit;
    }
}
