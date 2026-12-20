<?php
// db.php - database connection

const PG_UNIQUE_VIOLATION = '23505';

function loadEnv(string $path): array {
    $config = [];
    foreach (file($path, FILE_IGNORE_NEW_LINES | FILE_SKIP_EMPTY_LINES) as $line) {
        $line = trim($line);
        if ($line === '' || str_starts_with($line, '#')) {
            continue;
        }

        [$key, $value] = explode('=', $line, 2);
        $config[trim($key)] = trim($value);
    }

    return $config;
}

// no .env.local in prod
if (is_readable(__DIR__ . '/.env.local')) {
    $config = loadEnv(__DIR__ . '/.env.local');
}
else {
    $config = [
        'DB_HOST' => getenv('DB_HOST'),
        'DB_PORT' => getenv('DB_PORT'),
        'DB_NAME' => getenv('DB_NAME'),
        'DB_USER' => getenv('DB_USER'),
        'DB_PASS' => getenv('DB_PASS'),
        'DB_SSLMODE' => getenv('DB_SSLMODE') ?: 'require',
        'APP_SECRET' => getenv('APP_SECRET') ?: '',
        'RELAY_API_KEY' => getenv('RELAY_API_KEY') ?: '',
        'SMTP_PASS' => getenv('SMTP_PASS') ?: '',
        'SMTP_USER' => getenv('SMTP_USER') ?: '',
        'APP_URL' => getenv('APP_URL') ?: '',
    ];
}

try {
    $dsn = "pgsql:host={$config['DB_HOST']};port={$config['DB_PORT']};dbname={$config['DB_NAME']};sslmode={$config['DB_SSLMODE']}";
    $pdo = new PDO($dsn, $config['DB_USER'], $config['DB_PASS']);

    $pdo->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);
    $pdo->setAttribute(PDO::ATTR_DEFAULT_FETCH_MODE, PDO::FETCH_ASSOC);
    $pdo->setAttribute(PDO::ATTR_EMULATE_PREPARES, false);

    $pdo->exec('SET search_path TO boggle');
}
catch (PDOException $e) {
    die('Connexion à la base de données impossible');
}
