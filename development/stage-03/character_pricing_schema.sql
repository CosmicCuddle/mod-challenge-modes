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
