-- Stage 2 development schema. Review and test before any production release.
-- Supplemental only: no changes to characters or character_settings.
-- One confirmed selection per character; per-rule lifecycle is independent.
CREATE TABLE IF NOT EXISTS `naxx_challenge_run` (
  `guid` INT UNSIGNED NOT NULL,
  `schema_version` INT UNSIGNED NOT NULL,
  `activated_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`),
  CONSTRAINT `naxx_cr_schema_positive` CHECK (`schema_version` > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Frozen selection parameters, with independently mutable lifecycle fields.
-- xp_multiplier_bits stores the exact IEEE-754 binary32 value from the snapshot.
-- status: active, failed, completed; recovery transition belongs to Stage 4.
CREATE TABLE IF NOT EXISTS `naxx_challenge_rule` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `handler_version` INT UNSIGNED NOT NULL,
  `xp_multiplier_bits` INT UNSIGNED NOT NULL,
  `disable_level` INT UNSIGNED NOT NULL,
  `item_reward_amount` INT UNSIGNED NOT NULL,
  `status` ENUM('active','failed','completed') NOT NULL DEFAULT 'active',
  `ended_at` BIGINT UNSIGNED NULL,
  PRIMARY KEY (`guid`, `rule_id`),
  CONSTRAINT `naxx_rule_run_fk` FOREIGN KEY (`guid`)
    REFERENCES `naxx_challenge_run` (`guid`),
  CONSTRAINT `naxx_rule_version_positive` CHECK (`handler_version` > 0),
  CONSTRAINT `naxx_rule_end_consistent` CHECK (
    (`status` = 'active' AND `ended_at` IS NULL) OR
    (`status` IN ('failed','completed') AND `ended_at` IS NOT NULL))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Original per-rule, per-level reward policy. Not a new combination bonus.
-- One reward of each existing kind per level, as in the legacy config.
CREATE TABLE IF NOT EXISTS `naxx_challenge_milestone` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `level` TINYINT UNSIGNED NOT NULL,
  `reward_kind` ENUM('title','talent','item','achievement') NOT NULL,
  `reward_value` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`, `rule_id`, `level`, `reward_kind`),
  CONSTRAINT `naxx_milestone_rule_fk` FOREIGN KEY (`guid`, `rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`, `rule_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- A claim must refer to a captured reward. Its unique key prevents a second
-- claim for that character/rule/milestone/kind. Granting and claiming must
-- be coordinated transactionally by runtime code; this table alone is not
-- sufficient to make a grant exactly once.
CREATE TABLE IF NOT EXISTS `naxx_challenge_reward_claim` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `level` TINYINT UNSIGNED NOT NULL,
  `reward_kind` ENUM('title','talent','item','achievement') NOT NULL,
  `claimed_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`, `rule_id`, `level`, `reward_kind`),
  CONSTRAINT `naxx_claim_milestone_fk` FOREIGN KEY
    (`guid`, `rule_id`, `level`, `reward_kind`)
    REFERENCES `naxx_challenge_milestone`
    (`guid`, `rule_id`, `level`, `reward_kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Death level is captured at the authoritative death event, never inferred
-- from the character's later level. Recovery transitions belong to Stage 4.
CREATE TABLE IF NOT EXISTS `naxx_challenge_hardcore_death` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'hardcore',
  `death_level` TINYINT UNSIGNED NOT NULL,
  `died_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`),
  CONSTRAINT `naxx_hc_death_rule_fk` FOREIGN KEY (`guid`, `rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`, `rule_id`),
  CONSTRAINT `naxx_hc_death_valid` CHECK
    (`rule_id` = 'hardcore' AND `death_level` > 0 AND `died_at` > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Pending Semi-Hardcore creature-death penalty; only the original worn
-- item GUIDs are eligible for removal. Cleared with inventory/gold save.
CREATE TABLE IF NOT EXISTS `naxx_challenge_semi_pending` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'semi-hardcore',
  `died_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`),
  CONSTRAINT `naxx_semi_pending_rule_fk` FOREIGN KEY (`guid`, `rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`, `rule_id`),
  CONSTRAINT `naxx_semi_pending_valid` CHECK (`rule_id` = 'semi-hardcore' AND `died_at` > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `naxx_challenge_semi_pending_item` (
  `guid` INT UNSIGNED NOT NULL,
  `item_guid` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`, `item_guid`),
  CONSTRAINT `naxx_semi_pending_item_fk` FOREIGN KEY (`guid`)
    REFERENCES `naxx_challenge_semi_pending` (`guid`) ON DELETE CASCADE,
  CONSTRAINT `naxx_semi_pending_item_valid` CHECK (`item_guid` > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
