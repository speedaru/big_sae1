<?php
// mail.php - sends the emails

use PHPMailer\PHPMailer\PHPMailer;
use PHPMailer\PHPMailer\Exception;

require_once __DIR__ . '/phpmailer/Exception.php';
require_once __DIR__ . '/phpmailer/PHPMailer.php';
require_once __DIR__ . '/phpmailer/SMTP.php';

const RESET_LIFETIME_SECONDS = 30 * 60;

const RELAY_URL = 'https://tfressin.fr/elearning/api/v1/send';
const RELAY_TIMEOUT_SECONDS = 10;
const RELAY_ACCEPTED = 202;

const SMTP_HOST = 'partage.univ-eiffel.fr';
const SMTP_PORT = 465;

// returns true if the mail was sent
function sendResetEmail(string $to, string $link, array $config): bool {
    // the key is only set online
    if (!empty($config['RELAY_API_KEY'])) {
        return sendWithRelay($to, $link, $config['RELAY_API_KEY']);
    }

    return sendWithSmtp($to, $link, $config['SMTP_USER'] ?? '', $config['SMTP_PASS'] ?? '');
}

function sendWithRelay(string $to, string $link, string $key): bool {
    $body = json_encode(['type' => 'password_reset', 'to' => $to, 'link' => $link], JSON_UNESCAPED_SLASHES);

    $request = curl_init(RELAY_URL);
    curl_setopt_array($request, [
        CURLOPT_POST => true,
        CURLOPT_POSTFIELDS => $body,
        CURLOPT_HTTPHEADER => ['Authorization: Bearer ' . $key, 'Content-Type: application/json'],
        CURLOPT_RETURNTRANSFER => true,
        CURLOPT_TIMEOUT => RELAY_TIMEOUT_SECONDS,
    ]);
    $response = curl_exec($request);
    $code = (int) curl_getinfo($request, CURLINFO_RESPONSE_CODE);

    if ($response === false || $code !== RELAY_ACCEPTED) {
        // never log the link or the address
        error_log('relay failed, code ' . $code);
        return false;
    }

    return true;
}

function sendWithSmtp(string $to, string $link, string $user, string $password): bool {
    if ($user === '' || $password === '') {
        error_log('mail not sent, SMTP_USER or SMTP_PASS is empty');
        return false;
    }

    $mail = new PHPMailer(true);

    try {
        // server
        $mail->isSMTP();
        $mail->Host = SMTP_HOST;
        $mail->Port = SMTP_PORT;
        $mail->SMTPSecure = PHPMailer::ENCRYPTION_SMTPS;
        $mail->SMTPAuth = true;
        $mail->Username = $user;
        $mail->Password = $password;

        // message
        $mail->CharSet = 'UTF-8';
        $mail->setFrom($user, 'Boggle');
        $mail->addAddress($to);
        $mail->Subject = 'Réinitialisation de votre mot de passe';
        $mail->Body = "Pour choisir un nouveau mot de passe, ouvrez ce lien :\n" . $link . "\n\nIl ne fonctionne qu'une fois, pendant " . (RESET_LIFETIME_SECONDS / 60) . " minutes. Si vous n'avez rien demandé, ignorez ce message.";
        $mail->send();
    }
    catch (Exception $e) {
        // ErrorInfo can contain the address
        error_log('mail not sent by smtp');
        return false;
    }

    return true;
}
