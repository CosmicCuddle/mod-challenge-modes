-- SELECT only; broad numeric candidates, not semantic collision proof.
-- Verify installed schema before execution. Preserve all matching rows.
SELECT 'Condition numeric references' AS CheckName, COUNT(*) AS Matches FROM conditions
WHERE (SourceEntry BETWEEN 6310 AND 6334 OR SourceEntry BETWEEN 6340 AND 6363)
OR (ConditionValue1 BETWEEN 6310 AND 6334 OR ConditionValue1 BETWEEN 6340 AND 6363)
OR (ConditionValue2 BETWEEN 6310 AND 6334 OR ConditionValue2 BETWEEN 6340 AND 6363)
OR (ConditionValue3 BETWEEN 6310 AND 6334 OR ConditionValue3 BETWEEN 6340 AND 6363)
UNION ALL
SELECT 'SmartAI numeric references', COUNT(*) FROM smart_scripts
WHERE (event_param1 BETWEEN 6310 AND 6334 OR event_param1 BETWEEN 6340 AND 6363)
OR (event_param2 BETWEEN 6310 AND 6334 OR event_param2 BETWEEN 6340 AND 6363)
OR (event_param3 BETWEEN 6310 AND 6334 OR event_param3 BETWEEN 6340 AND 6363)
OR (event_param4 BETWEEN 6310 AND 6334 OR event_param4 BETWEEN 6340 AND 6363)
OR (event_param5 BETWEEN 6310 AND 6334 OR event_param5 BETWEEN 6340 AND 6363)
OR (event_param6 BETWEEN 6310 AND 6334 OR event_param6 BETWEEN 6340 AND 6363)
OR (action_param1 BETWEEN 6310 AND 6334 OR action_param1 BETWEEN 6340 AND 6363)
OR (action_param2 BETWEEN 6310 AND 6334 OR action_param2 BETWEEN 6340 AND 6363)
OR (action_param3 BETWEEN 6310 AND 6334 OR action_param3 BETWEEN 6340 AND 6363)
OR (action_param4 BETWEEN 6310 AND 6334 OR action_param4 BETWEEN 6340 AND 6363)
OR (action_param5 BETWEEN 6310 AND 6334 OR action_param5 BETWEEN 6340 AND 6363)
OR (action_param6 BETWEEN 6310 AND 6334 OR action_param6 BETWEEN 6340 AND 6363);
-- Review matched types/parameter positions against pinned core before allocation.
-- Not exhaustive: source/config, other tables, effective DBCs and reservations remain.
