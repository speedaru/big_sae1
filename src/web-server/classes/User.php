<?php
// classes/User.php - a player account

class User {
    // same limits as the player table
    public const MIN_USERNAME_LENGTH = 3;
    public const MAX_USERNAME_LENGTH = 32;

    public const MIN_PASSWORD_LENGTH = 12;

    private ?int $id;
    private string $username;
    private string $email;
    private string $passwordHash;

    public function __construct(string $username, string $email, string $passwordHash, ?int $id = null) {
        $username = trim($username);
        $email = strtolower(trim($email));

        if (mb_strlen($username) < self::MIN_USERNAME_LENGTH || mb_strlen($username) > self::MAX_USERNAME_LENGTH) {
            throw new InvalidArgumentException('Le pseudo doit contenir entre ' . self::MIN_USERNAME_LENGTH . ' et ' . self::MAX_USERNAME_LENGTH . ' caractères.');
        }
        if (!filter_var($email, FILTER_VALIDATE_EMAIL)) {
            throw new InvalidArgumentException('Adresse e-mail invalide.');
        }

        $this->username = $username;
        $this->email = $email;
        $this->passwordHash = $passwordHash;
        $this->id = $id;
    }

    public static function create(string $username, string $email, string $password): self {
        return new self($username, $email, self::hashPassword($password));
    }

    public static function hashPassword(string $password): string {
        if (mb_strlen($password) < self::MIN_PASSWORD_LENGTH) {
            throw new InvalidArgumentException('Le mot de passe doit contenir au moins ' . self::MIN_PASSWORD_LENGTH . ' caractères.');
        }

        return password_hash($password, PASSWORD_DEFAULT);
    }

    public function verifyPassword(string $password): bool {
        return password_verify($password, $this->passwordHash);
    }

    public function getId(): ?int {
        return $this->id;
    }

    public function getUsername(): string {
        return $this->username;
    }

    public function getEmail(): string {
        return $this->email;
    }

    public function getPasswordHash(): string {
        return $this->passwordHash;
    }
}
