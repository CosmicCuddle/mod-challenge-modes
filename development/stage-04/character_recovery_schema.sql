-- Stage 4 isolated development only. Apply after Stage 2 and Stage 3.
-- One permanent receipt per recorded Hardcore death. The original failed
-- lifecycle, death row, reward claims and other rules are not rewritten.
-- FK establishes death-row existence, not exact death identity; guarded
-- transitions and the policy reader must compare level/time with the parent.
CREATE TABLE IF NOT EXISTS `naxx_challenge_hardcore_recovery` (
  `guid` INT UNSIGNED NOT NULL,
  `death_level` TINYINT UNSIGNED NOT NULL,
  `died_at` BIGINT UNSIGNED NOT NULL,
  `accepted_at` BIGINT UNSIGNED NOT NULL,
  `phase` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `delivered_at` BIGINT UNSIGNED NULL,
  PRIMARY KEY (`guid`),
  CONSTRAINT `naxx_hc_recovery_death_fk` FOREIGN KEY (`guid`)
    REFERENCES `naxx_challenge_hardcore_death` (`guid`),
  CONSTRAINT `naxx_hc_recovery_identity` CHECK
    (`death_level` >= 11 AND `died_at` > 0 AND `accepted_at` >= `died_at`),
  CONSTRAINT `naxx_hc_recovery_phase` CHECK (
    (`phase` = 1 AND `delivered_at` IS NULL) OR
    (`phase` = 2 AND `delivered_at` IS NOT NULL AND `delivered_at` >= `accepted_at`))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
