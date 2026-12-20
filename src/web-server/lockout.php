<?php
// lockout.php - failed login limit

const MAX_EMAIL_FAILURES = 5;
const MAX_IP_FAILURES = 20;
const LOCKOUT_SECONDS = 15 * 60;
const ATTEMPT_KEEP_SECONDS = 60 * 60;

// hash of a random password, same verify time for unknown emails
const DUMMY_PASSWORD_HASH = '$2y$10$/qDJ0ea6j/8Sjho9cjcgouuPpnV.6..Z4P9lcI8xjaNUuoWGdfxPW';

function hashAttemptKey(string $value, string $secret): string {
    if ($secret === '') {
        throw new RuntimeException('APP_SECRET n’est pas défini');
    }

    // plain sha256 of an ip is easy to brute force
    return hash_hmac('sha256', $value, $secret);
}

function isLockedOut(PDO $pdo, string $email, string $secret): bool {
    // delete old attempts
    $query = $pdo->prepare('DELETE FROM login_attempt WHERE attempted_at < :limit');
    $query->execute(['limit' => date('c', time() - ATTEMPT_KEEP_SECONDS)]);

    $since = date('c', time() - LOCKOUT_SECONDS);

    // failures for this email
    $query = $pdo->prepare('SELECT COUNT(*) FROM login_attempt WHERE email_hash = :hash AND attempted_at > :since');
    $query->execute(['hash' => hashAttemptKey($email, $secret), 'since' => $since]);
    $emailFailures = (int) $query->fetchColumn();

    // failures from this ip
    $query = $pdo->prepare('SELECT COUNT(*) FROM login_attempt WHERE ip_hash = :hash AND attempted_at > :since');
    $query->execute(['hash' => hashAttemptKey($_SERVER['REMOTE_ADDR'] ?? '', $secret), 'since' => $since]);
    $ipFailures = (int) $query->fetchColumn();

    return $emailFailures >= MAX_EMAIL_FAILURES || $ipFailures >= MAX_IP_FAILURES;
}

function recordFailure(PDO $pdo, string $email, string $secret): void {
    $query = $pdo->prepare('INSERT INTO login_attempt (email_hash, ip_hash) VALUES (:email, :ip)');
    $query->execute(['email' => hashAttemptKey($email, $secret), 'ip' => hashAttemptKey($_SERVER['REMOTE_ADDR'] ?? '', $secret)]);
}
