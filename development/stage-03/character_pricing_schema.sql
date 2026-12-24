-- Stage 3 additive development migration. Apply after Stage 2 schema on a disposable database only.
CREATE TABLE IF NOT EXISTS `naxx_challenge_cost_profile` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'cost-of-living',
  `riding_quarters` TINYINT UNSIGNED NOT NULL,
  `mount_quarters` TINYINT UNSIGNED NOT NULL,
  `class_quarters` TINYINT UNSIGNED NOT NULL,
  `profession_quarters` TINYINT UNSIGNED NOT NULL,
  `vendor_quarters` TINYINT UNSIGNED NOT NULL,
  `flight_quarters` TINYINT UNSIGNED NOT NULL,
  `repair_quarters` TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`),
  CONSTRAINT `naxx_cost_rule_fk` FOREIGN KEY (`guid`,`rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`,`rule_id`),
  CONSTRAINT `naxx_cost_rule_valid` CHECK (`rule_id`='cost-of-living'),
  CONSTRAINT `naxx_cost_rates_valid` CHECK (`riding_quarters` BETWEEN 4 AND 20 AND `mount_quarters` BETWEEN 4 AND 20 AND `class_quarters` BETWEEN 4 AND 20 AND `profession_quarters` BETWEEN 4 AND 20 AND `vendor_quarters` BETWEEN 4 AND 20 AND `flight_quarters` BETWEEN 4 AND 20 AND `repair_quarters` BETWEEN 4 AND 20)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Version 3 captures a complete, nonempty reviewed revision per run.
-- Additive: existing version 1/2 rows are neither rewritten nor inferred.
CREATE TABLE IF NOT EXISTS `naxx_challenge_cost_override` (
  `guid` INT UNSIGNED NOT NULL,
  `revision` INT UNSIGNED NOT NULL,
  `entry_count` SMALLINT UNSIGNED NOT NULL,
  `offer_kind` TINYINT UNSIGNED NOT NULL,
  `npc_entry` INT UNSIGNED NOT NULL,
  `offer_id` INT UNSIGNED NOT NULL,
  `category` TINYINT UNSIGNED NOT NULL,
  `reason` VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  PRIMARY KEY (`guid`,`offer_kind`,`npc_entry`,`offer_id`),
  CONSTRAINT `naxx_cost_override_profile_fk` FOREIGN KEY (`guid`) REFERENCES `naxx_challenge_cost_profile` (`guid`),
  CONSTRAINT `naxx_cost_override_fields` CHECK (`revision` > 0 AND `entry_count` BETWEEN 1 AND 128 AND `npc_entry` > 0 AND `offer_id` > 0 AND CHAR_LENGTH(`reason`) > 0),
  CONSTRAINT `naxx_cost_override_category` CHECK ((`offer_kind`=1 AND `category` IN (0,2,3) AND NOT (`npc_entry`=3690 AND `offer_id`=90068)) OR (`offer_kind`=2 AND `category` IN (1,4)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Recovery journal foundation only. No runtime service is armed by this DDL.
-- One unresolved attempt per character across all NPC service kinds.
-- Resolution retains the original evidence; no age-based expiry or deletion.
CREATE TABLE IF NOT EXISTS `naxx_challenge_payment_attempt` (
  `attempt_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `guid` INT UNSIGNED NOT NULL,
  `service_kind` TINYINT UNSIGNED NOT NULL,
  `npc_guid` BIGINT UNSIGNED NOT NULL,
  `offer_id` INT UNSIGNED NOT NULL,
  `quantity` INT UNSIGNED NOT NULL,
  `copper` INT UNSIGNED NOT NULL,
  `balance_before` INT UNSIGNED NOT NULL,
  `prepared_at` BIGINT UNSIGNED NOT NULL,
  `resolution` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `resolved_at` BIGINT UNSIGNED NULL,
  `reviewer_guid` INT UNSIGNED NULL,
  `review_note` VARCHAR(255) NULL,
  `open_guid` INT UNSIGNED GENERATED ALWAYS AS (IF(`resolution`=0,`guid`,NULL)) STORED,
  PRIMARY KEY (`attempt_id`),
  UNIQUE KEY `naxx_payment_one_open` (`open_guid`),
  KEY `naxx_payment_history` (`guid`,`attempt_id`),
  CONSTRAINT `naxx_payment_profile_fk` FOREIGN KEY (`guid`) REFERENCES `naxx_challenge_cost_profile` (`guid`),
  CONSTRAINT `naxx_payment_input` CHECK (`service_kind` BETWEEN 1 AND 4 AND `npc_guid`>0 AND `quantity`>0 AND `prepared_at`>0 AND `copper`<=`balance_before` AND `balance_before`<=2147483646 AND (`offer_id`>0 OR `service_kind`=4)),
  CONSTRAINT `naxx_payment_resolution` CHECK ((`resolution`=0 AND `resolved_at` IS NULL AND `reviewer_guid` IS NULL AND `review_note` IS NULL) OR
      (`resolution` BETWEEN 1 AND 3 AND `resolved_at` IS NOT NULL AND `resolved_at`>=`prepared_at` AND `reviewer_guid` IS NOT NULL AND `reviewer_guid`>0 AND `review_note` IS NOT NULL AND CHAR_LENGTH(TRIM(`review_note`))>0))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
