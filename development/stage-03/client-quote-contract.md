# Stage 3 — Client quote and confirmation decision package

Owner: CosmicCuddle. Status: **owner-approved policies for isolated implementation, 19 December 2026**. Final confirmation interface and flight interruption refunds remain subject to review. No activation, stable merge or deployment.
Source: exact core ddb82ca9262829202473ac5be7a343b7e289fafb, pricing audit and approved v1.4 handover.

## Why an additional interface is necessary

- Trainer list and vendor list carry monetary values, so existing native
  packets can present the adjusted trainer spell or vendor bundle quote.
- TaxiHandler.cpp SendTaxiMenu (SMSG_SHOWTAXINODES) carries a constant,
  flightmaster GUID, source node and availability bitmask. No fare field.
  Actual route is selected by CMSG_ACTIVATETAXI or CMSG_ACTIVATETAXIEXPRESS.
  We cannot assume the stock client taxi map displays the adjusted charge.
- NPCHandler.cpp HandleRepairItemOpcode reads NPC GUID, item GUID (zero
  for all) and guild flag. Server calculates real repair costs from DBC,
  effective discount, global rate and final hook; this request does not
  carry the client's quote. Do not assume client repair tooltip agrees.
- No addon or DBC change has been approved. Do not change shared DBC prices
  or reputation to make one character's local display look correct.

## Implemented backend, not a UI

QuoteNpcTaxiRoute validates live NPC interaction, source, route nodes and
  path existence; returns exact per-leg and total candidate through the
  same final pricing resolver used by activation. No money or flight state
  changed by the quote implementation itself.
QuoteDurabilityRepair uses the same pricing resolver and inventory
  enumeration as repair, checks funding and sums checked copper. Caller
  must supply effective discount (including existing script adjustments)
  and validate NPC; it does not execute legacy mutable interaction hooks.
  Existing hooks require audit before treating repeated quote calls as
  guaranteed side-effect free.
Prices are conditional on current data and policy, not purchase promises.
Both quote APIs are restricted to active native pricing; actual enrollment
remains disabled.

## Recommended owner decision — no mandatory addon

Use an explicit, server-authoritative confirmation for affected manual
  NPC flight and repair requests, not a silent surcharge. Show total
  copper in gold/silver/copper plus the affected service; warn that the
  stock interface may show an unmodified estimate. First selection
  only obtains quote, no charge or service. Confirm through a supported
  3.3.5a UI mechanism (candidate: gossip confirmation or repeat selection
  with clear instructions; verify actual client UX before choosing).
  Alternative: a dedicated optional addon may present the quote, but an
  addon is not necessary if a server-side UI can meet acceptance.
  Do not publish a new mandatory client requirement without approval.

Confirmation candidate must bind character, service, interacting NPC,
  route or item selection, funding type, effective price, relevant
  durability/route state, and a short-lived one-use request. Revalidate
  eligibility/interaction, current quote and funds before consuming;
  changed state or price cancels and requests a fresh quote. No client
  supplied copper is trusted. Cancel on logout, transfer, expiration,
  changed service or NPC interaction loss. Never use a quote to override
  Individual Progression or custom travel restrictions. Direct authorized
  bot calls still require the native price/funds checks; decide how bot
  command consent and display fit the final UI. Do not add public commands
  or packet handlers until design accepted.

## Approved gameplay policies (isolated implementation only)

1. Vendor quantities: use displayed effective BuyCount bundle price times
   quantity for consistency with stock packet and bot quotes. Rare zero
   per-bundle/positive aggregate mismatch: refuse that multi-bundle request
   instead of making it free or charging an undisclosed total. Keep true
   zero-cost offers free.
2. Mixed currencies: scale only the existing positive copper component;
   honor, arena points and token requirements untouched. Zero-copper
   offers unchanged. Replace provisional mixed-cost refusal only once
   approved and tested.
3. Flights: use checked sum of individually discounted/scaled leg prices
   as displayed total; keep scripted/quest transport excluded. Recommend
   full route debit at confirmed departure (including instant travel)
   only with a safe startup failure refund and persisted paid-route
   marker preventing a second debit on resume. Decide whether remaining
   unused legs are refunded on forced interruption; do not silently
   change existing staged payment or add refund policy. Existing dormant
   candidate preserves leg-by-leg payment and is not accepted for rollout.
4. Repair-all: recommend quote complete eligible inventory cost and refuse
   if insufficient funds rather than start a partial repair unexpectedly.
   Preserve single-item repair and legitimate free non-NPC operations.
   Need all-or-nothing or explicit accepted partial-repair policy,
   accounting for actual failure/price changes. Guild-funded repair
   remains prohibited per already approved decision.
5. Category classification: riding skill grant takes priority, class
   training otherwise class, profession evidence or tradeskill trainer
   profession, verified learned mount item mount. Pet-only and
   independently approved fixed-price Greater Plainsrunning rite excluded
   pending owner confirmation; ambiguous or malformed metadata held for
   review. Propose narrowly scoped administrator overrides keyed by
   trainer NPC + spell or vendor NPC + item, with validated category,
   explicit exception reason and revision; no silent reclassification
   of an active run. Confirm whether to capture override revision in the
   frozen profile or retain a versioned immutable classification table.
   Do not introduce an unapproved migration/config contract.
6. Draft name and rates: Cost of Living; riding 2.50x, mount 2.50x,
   class 3.00x, profession 2.00x, vendor 1.50x, flight 2.00x, repair
   2.00x. Values from v1.4 approved for isolated implementation. Public release is not authorised.

## Exit requirements

Actual 3.3.5a UI quote/payment tests, interrupted/failed route semantics,
  quote revalidation, ordinary nonparticipant regression, bot delegation
  and true learning receipt, standard/custom catalogue and override
  acceptance, all carried Stage 2 requirements. No activation or stable
  merge before owner authorization. No Stage 4 progression.

## Owner approval record
CosmicCuddle: "I approve the seven proposed Stage 3 gameplay policies, Cost of Living name and draft multipliers for isolated implementation. Preserve all existing custom modifications and outstanding testing obligations. Flight interruption refunds and the final confirmation interface remain subject to review. No production deployment, stable merges or Stage 4 commencement. Please continue."
Implementation may proceed under the above scope; precise override persistence, startup refund integrity, repair atomicity, and client interface validation remain engineering acceptance gates. No final interface or interrupted-flight refund choice implied.

## One-use taxi confirmation backend — 19 December 2026

Core 00beebba71826374ef10946f2369a30b8767c838 exposes PrepareNpcTaxiConfirmation, ConfirmNpcTaxiRoute and CancelNpcServiceConfirmation for a future trusted UI/command adapter. The quote belongs to the Player and current WorldSession, stores NPC, map, instance, route and exact per-leg fares, and expires after a provisional 30-second monotonic interval. A new quote replaces the old one; matching confirmation consumes it before executing any service, including on failure. Different/stale IDs cannot consume the current quote. Re-entry is refused; teleport attempts, logout requests, session changes and pricing participation changes invalidate the pending quote. The raw confirmed-departure helper is private. Confirmation uses the existing exact debit, route revalidation and startup protection; no client-supplied price or route is accepted at confirmation.

No client or bot adapter is connected yet. No public opcode or gossip change, repair quote confirmation, or final UI approval is implied. Range/interaction is rechecked at confirmation, not continuously monitored. A pending request cannot survive Player destruction; eventual UI must clear visible stale quotes, including other service selections. The request ID is a per-Player sequence, not an authentication token: client dispatch must use the current authenticated Player/session and never allow cross-character selection. Native build and focused runtime/reentrancy/expiry/price-change/transfer tests remain necessary. Existing legacy pricing-player taxi activation still refuses without payment. Instant taxi, failure compensation durability, interruption refunds and all earlier release gates remain open.

## One-use equipment repair confirmation — 19 December 2026

Core 2f34a87bc38995a555fdee88fc61d0ed9121eeba extends the same Player/session-owned confirmation lifecycle to single-item and repair-all services. A replacement taxi or repair quote invalidates the other. Repair quotes bind NPC, selected item or full inventory repair scope, map/instance, session, expiry, and every damaged item's position, GUID, current/max durability and exact copper. Guild-bank requests are refused; personal zero-cost repairs remain valid when an actual damaged item is selected. Existing single-item GUID scope and repair-all inventory enumeration are preserved. The legacy repair discount hook and final price resolver are used during quote construction and revalidation, including after the mutable money hook; hook repeatability/side effects require actual stack testing. Matching confirmation consumes before payment; any changed item set, durability, position, price or eligibility rejects the quote. Exact total debit precedes existing noncharging restoration of verified identities. A post-debit state mismatch or later item mutation is logged for reconciliation, not blindly refunded. This is not a durable atomic repair transaction.

The legacy human repair packet refuses active pricing participants until a trusted UI adapter is connected; ordinary player behavior and existing direct bot repair APIs remain unchanged. No final interface, bot confirmation routing, public enrollment or deployment. Native and actual gameplay tests remain required; the provisional 30-second quote timeout is shared with taxi confirmation.

## Versioned administrator classification overrides — isolated candidate

Reviewed exact keys are NPC template entry + trainer spell or vendor item ID, with separate offer kinds and stable category IDs. A trainer override may select Riding, Class Training or Profession Training only; a vendor override may select Mount or Vendor only. Zero IDs, duplicate/unsorted keys, invalid categories, missing reasons and more than 128 rows are rejected. The established fixed Greater Plainsrunning rite (3690/90068) cannot be overridden. Pet-trainer and unknown-trainer-type overrides are not applied; free services and existing eligibility, progression and non-copper rules remain unchanged. Trainer overrides still require the root spell to exist. The reviewed custom catalogue must verify real NPC/offer relationships and spell/item semantics before a revision is admitted; syntactic validation alone is not catalogue approval.

Engineering storage decision: keep version 1 legacy and version 2 pricing-only snapshots unchanged; a version 3 snapshot copies the entire reviewed nonempty override set, revision, count and reason into per-character additive rows inside the original enrollment transaction. Revision 0 has no override rows and uses automatic classification. Positive revisions require a sorted, complete nonempty set. No mutable global lookup or automatic live reclassification. Missing or inconsistent rows fail loading; a new migration is required before this candidate can read existing snapshots. Do not modify an active snapshot directly or delete referenced rows. This protects against ordinary future revision changes and missing rows, not a privileged direct database edit or future changes to the underlying automatic classifier/DBC data. No administrator publication/editor, catalogue admission workflow or enrollment has been enabled. The 128-row cap and narrow ASCII reason contract are provisional engineering limits; review actual catalogue and storage requirements before release. No production migration or installation.

### Loaded catalogue admission guard

Before appending any new run SQL, ValidateNewRunOverrideCatalogue checks every frozen override against the loaded CreatureTemplate and native default trainer mapping or loaded vendor item list, requiring the relevant template NPC flag and existing root spell/item. It accepts only class, mount and tradeskill trainer types; rejects pet/unknown types, missing IDs and NPC/offer mismatches. The entire proposed revision is refused before any transaction append if one entry fails. The native price hooks still only affect copper after the real service eligibility checks. This is a conservative admission boundary, not proof of intended category or actual gameplay. Native gossip-selected non-default trainer lists, dynamic/spawn-only flags and script-generated offers require separately verified evidence before admission; none are silently added. Existing saved runs are not re-admitted against a later mutable catalogue at login. No revision has been populated or published. Actual catalogue review, source provenance and semantic approval of each override remain required.

### Provisional explicit Playerbot command adapter

The isolated pinned Playerbots patch routes an explicit existing master chat repair command and explicit numbered taxi route selection through Prepare/Confirm APIs, exact funds and verified receipts. No temporary gold grants, direct repair debit, or legacy incremental taxi activation for active pricing. Taxi list reports native prices or unavailable; out-of-range numeric selection is rejected. Automatic follower packets and saved-route departure remain uncharged and refused for pricing participants pending owner consent policy; ordinary bots keep legacy scheduling and repair behavior. Existing master command authorization is a provisional candidate, not approval of the final bot confirmation interface; explicit command execution currently confirms the fresh server quote internally, not a separate visible Confirm/Cancel interaction. Verify command source and owner at dispatch, actual chat behavior, delegated permissions, no automatic debit, repair and taxi success/failure, pricing display and no regression before activation. No new public command or human UI, no production deployment.

## Owner approval and native gossip candidate — 19 December 2026

CosmicCuddle: "I approve the six recommended Stage 3 gameplay policies for isolated development and testing. Preserve all existing custom modifications and outstanding testing obligations. No production deployment, stable merges, enrollment activation or Stage 4 commencement. Please continue." Approved: native gossip Confirm/Cancel with exact server-calculated charge; verified failed-startup reversal; no automatic refund after successful departure; retain server-caused interruption evidence for reconciliation; temporarily refuse unsupported instant NPC transport; explicit master consent for delegated bot flights/repairs. These are scoped development approvals, not stage acceptance. Shared payment ownership and durable evidence remain blocked by Coordination #91 (no response at check).

Core fb81f8e9cab5ea47fabd17130d88fe947e6631e7 adds native taxi (normal/express) and repair request adapters, exact server price in gold/silver/copper and destination/service label, zero BoxMoney, unique bounded request-derived menu ID, reserved option IDs and explicit current-menu marker reset by ordinary menu mutation/clear/close. MiscHandler intercepts matching/stale packet pairs before native/script/AI gossip dispatch, verifies current menu/NPC/request/service/option and empty additional packet payload, closes/clears display and calls only matching backend; cancel makes no debit. Existing quote expiry, revalidation, logout/teleport and session cancellation preserved; native gossip hello/trainer/vendor/taxi menu openings invalidate pending quotes. Express packet active path checks bounded count and remaining payload before read. No fabricated taxi success reply before departure. Existing ordinary paths remain on native handlers. Candidate English text/default DBC locale and packet ID namespace (0xC5xxxxxx and two specific option IDs) require real stock-client rendering/round-trip and installed custom script collision checks. Native menu may not replace/close taxi map or merchant UI cleanly, including cancel/error response; no client acceptance claimed. Pending quote invalidation on interaction loss/reentry, other UI transitions and invalidated open display require runtime review; backend still checks live interaction at confirmation. No actual journal execution, forced interruption evidence persistence or final bot consent UX in this commit. Existing explicit master command adapter remains provisional, no automatic follower/repair debit. Build covers 29 selected units including TaxiHandler and GossipDef; no whole-world link or gameplay proof. No production changes.

## Explicit delegated flight/repair consent — 19 December 2026

Core e8c3eb955d915378c3859a40587c797b83d87ff3 binds the existing one-use server quote to original master GUID and session plus service kind and request ID. ConfirmNpcServiceForMaster consumes the bound consent then invokes exact existing backend; ordinary direct confirmation refuses while a delegated binding exists. Cancel clears both. Trusted adapter must separately verify current master ownership; no public client-supplied price or authority inferred from the request number. Pinned Playerbots patch: explicit master chat only, no autonomous/follower packet consent; taxi ? lists stable path IDs and indicative native quotes, taxi <path-id> issues exact quote, taxi confirm <id> confirms; taxi clear cancels. repair issues exact repair-all quote, repair confirm <id> pays, repair cancel cancels. Strict decimal parse; bot's own funds only, 30-second backend expiry, no automatic retry, no repair death-counter reset until verified completion. Ordinary paths retained (existing bounds guard remains). Need actual chat command routing, master/group addressing, message delivery, ownership change, session lifetime/reuse, queued commands, native UI and gameplay tests. A master quote is not durable payment proof; #91 still blocks journal execution. No source repo Playerbots mutation, no production/enrollment/stable merge/Stage 4.

## Prepaid taxi interruption observations — 19 December 2026

Core e99916e1e5556f8e0c764c794df89bcee9eba400 records in-memory confirmed departure (character, quote ID, source/destination, paid copper and serialized route) and prepaid remaining-route observations before destructive cleanup. Explicit observations: teleport without continuation, battleground transfer, cross-map transfer refused, movement path build failure, early finalize, cleanup with remaining legs, resume missing mount/invalid path/no matching segment/movement not started, malformed saved paid-route marker. Startup guard excludes reversal-eligible initial attempts from interruption reporting; final node-only cleanup does not produce remaining-leg evidence. Invalid prepaid resume path bounds/empty/null entry are refused rather than dereferenced. Ordinary routes unchanged. Remaining fares are not unused-service entitlement or refund amount; multiple observations can describe one interruption, logout/destruction and administrative action may also produce early finalize, no cause attribution from these logs alone. No automatic refunds or mutation of payment journal; existing exact startup reversal retained. Logs are operational evidence subject to configured logging/retention and are NOT durable atomic payment receipts. Paid marker malformed-load log retains bounded length only, no raw corrupt database content. Need full runtime test of departure/arrival/map transition/reconnect/logout/forced teleport, and proof of durable evidence retention under shared writer #91. No new production logging settings or deployment; native coverage 31 selected units adds MotionMaster and MovementHandler.

## Targeted delegated confirmation — 20 December 2026

Exact pinned Playerbots source audit: ExternalEventHelper::ParseChatCommand splits longest recognized trigger name and passes remaining parameters; ChatTriggerContext maps taxi and repair, ChatCommandTrigger propagates source/param/owner. PlayerbotMgr::HandleCommand distributes a command to multiple managed bots and master-controlled random bots. Thus a local numeric request ID alone cannot distinguish two different bots' pending quotes. Require exact target name prefix in the confirmation parameter (e.g. repair confirm Examplebot:12 or taxi confirm Examplebot:12). A nonmatching target returns without consuming any quote; strict numeric parsing and current master/GUID/session/service/request binding retained. Ordinary bots ignore this specifically reserved targeted confirmation syntax instead of entering legacy repair or saved-route paths if a group message reaches them; all unrelated ordinary commands unchanged. First quote command unchanged and may quote more than one bot; each payment needs its own explicit target. Actual chat/whisper/group filters, delivery and multi-bot runtime tests outstanding; token not an authentication secret, nor durable replay protection across process restart. Existing per-Player lifetime IDs and 30-second expiry retained. No core change or new persistence.
