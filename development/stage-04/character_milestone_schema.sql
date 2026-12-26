-- Dormant Stage 4 evidence ledger. No runtime writer, reward delivery,
-- historical import, or production migration authorized.
-- One logical milestone per character/rule/level across catalogue revisions.
-- Existing one-run-per-character invariant applies. Revision identifies
-- frozen interpretation; it is NOT part of the uniqueness key.
CREATE TABLE IF NOT EXISTS `naxx_challenge_level_evidence` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `level` TINYINT UNSIGNED NOT NULL,
  `catalogue_revision` INT UNSIGNED NOT NULL,
  `run_activated_at` BIGINT UNSIGNED NOT NULL,
  `reached_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`,`rule_id`,`level`),
  CONSTRAINT `naxx_level_evidence_rule_fk` FOREIGN KEY (`guid`,`rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`,`rule_id`),
  CONSTRAINT `naxx_level_evidence_valid` CHECK
    (`level` IN (60,70,80) AND `catalogue_revision` > 0 AND
     `run_activated_at` > 0 AND `reached_at` >= `run_activated_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- One logical raid award per character and stable raid key, not per lockout
-- or catalogue revision. Only dedicated Hardcore evidence; no chosen raid
-- catalogue, encounter criteria, bonus amounts or DBC IDs in this schema.
-- evidence_digest is a reference to an independently retained, verified
-- completion evidence record; a digest alone cannot establish completion.
CREATE TABLE IF NOT EXISTS `naxx_challenge_raid_evidence` (
  `guid` INT UNSIGNED NOT NULL,
  `rule_id` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'hardcore',
  `raid_key` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `expansion` TINYINT UNSIGNED NOT NULL,
  `catalogue_revision` INT UNSIGNED NOT NULL,
  `run_activated_at` BIGINT UNSIGNED NOT NULL,
  `completed_at` BIGINT UNSIGNED NOT NULL,
  `evidence_digest` BINARY(32) NOT NULL,
  PRIMARY KEY (`guid`,`raid_key`),
  CONSTRAINT `naxx_raid_evidence_rule_fk` FOREIGN KEY (`guid`,`rule_id`)
    REFERENCES `naxx_challenge_rule` (`guid`,`rule_id`),
  CONSTRAINT `naxx_raid_evidence_valid` CHECK
    (`rule_id` = 'hardcore' AND CHAR_LENGTH(`raid_key`) > 0 AND
     `expansion` IN (0,1,2) AND `catalogue_revision` > 0 AND
     `run_activated_at` > 0 AND `completed_at` >= `run_activated_at` AND
     `evidence_digest` <> UNHEX(REPEAT('00',32)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
