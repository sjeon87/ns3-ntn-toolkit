# NTN open research agenda

Distilled from `brainstorm.md` (412-item divergent dump), then filtered and
re-scoped. This file keeps only **open-ended** items: questions where the answer
is not already known, not mechanically derivable from a link budget or a spec
table, and where a defensible answer would change how someone designs or
operates a network.

**Excluded from here** (kept in `brainstorm.md` for scenario-building, but not
research): closed-form verifications (FSPL, Doppler, TA curves, dwell-time
statistics), spec-conformance measurements that only re-confirm a 3GPP formula,
single-parameter sweeps with a monotone predictable outcome, "measure X over a
pass" instrumentation tasks, model-calibration and tooling chores, and the
purely physical-layer waveform/antenna questions that belong to a PHY paper
rather than a network paper.

**Scope**: telecommunications system and network level — L2 stacks (MAC/RLC/PDCP),
control-plane signaling, OAM, routing, coexistence and interference/spectrum
coordination, mobility, inter-node interaction, core-network involvement,
satellite networks as infrastructure for AI services, AI techniques inside the
satellite network, orbital data centres, and energy saving on both the UE and
the terrestrial-network side.

Each item states the **question**, why it is **open**, and a suggested
**decidable outcome** (what artifact would settle it). Tags: `[R]` runnable on
the current toolkit, `[E]` needs a model extension, `[X]` needs a new subsystem.

---

## 1. MAC / RLC / PDCP under orbital dynamics

The recurring theme: every L2 timer and window in 3GPP was dimensioned for an
RTT that is roughly constant. In NTN the RTT is a *known deterministic function
of time*. Almost no L2 mechanism exploits that, and it is not obvious how much
is on the table.

1.1 `[E]` **Ephemeris-driven L2 parameter scheduling.** Can RLC poll timers, PDCP
reordering windows, t-Reassembly and discard timers be made *functions of orbital
time* rather than constants, and how much p99 latency and retransmission overhead
does that recover? Open because the specs assume scalar configuration; a
time-varying configuration needs new signaling and raises a stability question
(does the UE and gNB ever disagree about which value is in force?).
→ Outcome: a time-varying-timer L2 profile plus a measured p99/overhead delta vs
the best static configuration, at 3 altitudes.

1.2 `[E]` **Where should reliability live under a 25–540 ms RTT?** HARQ (can be
disabled in NTN), RLC ARQ, PDCP duplication, and application FEC all buy
reliability at different cost. The layering choice is usually inherited, not
designed. Is there a principled allocation rule as a function of (RTT, BLER,
fade correlation time, delay budget)?
→ Outcome: a decision rule validated across 4 traffic classes; show the
inherited default is suboptimal in a nameable region.

1.3 `[E]` **HARQ-disabled operation as a first-class mode.** With HARQ off, RLC
ARQ absorbs residual errors at a much coarser timescale. What is the right joint
(BLER target, MCS backoff, RLC poll strategy) operating point, and does the
answer differ for a fading-limited link vs a geometry-limited one?
→ Outcome: an operating-point map with the crossover where HARQ-on wins again.

1.4 `[E]` **PDCP reordering under route-level reordering.** In an ISL mesh the
network layer reorders packets because paths flip; PDCP was designed to absorb
*radio*-level reordering only. Do the two interact pathologically (window stalls,
spurious discards), and can PDCP be made path-change-aware?
→ Outcome: a demonstrated stall mechanism plus a fix, measured end-to-end.

1.5 `[E]` **Split-bearer steering with a predictable-latency leg.** In TN+NTN
dual connectivity, one leg's delay is *predictable seconds in advance*. Does a
scheduler that exploits the orbital forecast beat a reactive
delay-difference-based split, and by how much, once PDCP reordering cost is
counted honestly?
→ Outcome: forecast-aware vs reactive steering comparison including reordering
buffer occupancy, not just goodput.

1.6 `[E]` **Semi-persistent and configured-grant patterns matched to geometry.**
Periodic traffic on a link whose delay drifts monotonically during a pass: can
the grant pattern be pre-warped so the arrival at the gNB stays aligned, removing
per-transmission TA correction? What breaks when the UE's ephemeris is stale?
→ Outcome: a pre-warped grant design and its robustness envelope vs ephemeris age.

1.7 `[E]` **Buffer and AQM placement in a bent-pipe vs regenerative chain.**
Where should the queue physically live (UE, on-board, gateway, UPF) when the
bottleneck moves with the orbit? Bufferbloat-in-space is asserted in the
literature but rarely localized.
→ Outcome: a placement recommendation per payload architecture, with measured
p99 and loss.

1.8 `[E]` **Logical-channel prioritization when the cell is about to disappear.**
Should LCP weights change as the serving satellite's remaining service time
shrinks (drain the important queues first)? This is a genuinely new MAC input:
time-to-cell-death.
→ Outcome: a service-time-aware LCP variant vs standard LCP on per-5QI
completion rates across handovers.

1.9 `[E]` **Link adaptation from geometry instead of feedback.** CQI is always
stale at 7.5 km/s. Is a predictive MCS selector driven by ephemeris + a learned
fade residual better than outer-loop link adaptation, and what fraction of the
gap to a clairvoyant scheduler does it close?
→ Outcome: three-way comparison (reported CQI / OLLA / predictive) with the
clairvoyant upper bound as the yardstick.

1.10 `[E]` **Cross-layer interaction of beam hopping with L2 timers.** If a beam
is illuminated only 1/N of the time, RLC/PDCP see a duty-cycled channel that
looks like severe bursty loss. Which L2 mechanism fails first, and can the hop
schedule be exposed to L2 as assistance information?
→ Outcome: identification of the first-failing mechanism plus a
hop-schedule-aware L2 configuration.

1.11 `[?]` **Is a fourth L2 sublayer justified for NTN?** A "predictive delay
adaptation" sublayer between RLC and PDCP that absorbs deterministic delay
variation so PDCP sees a constant-RTT pipe. Probably over-engineering — but the
negative result would be informative.
→ Outcome: either a working design or a clear argument for why existing
sublayers suffice.

---

## 2. Control-plane signaling and procedure design

2.1 `[E]` **Minimum signaling to sustain a session across a satellite chain.**
What is the information-theoretic-ish floor on control-plane bytes per hour to
keep one UE connected across N consecutive serving satellites? Current
procedures were never optimized for a cell that dies every 3 minutes.
→ Outcome: a floor estimate plus a procedure sketch that approaches it, compared
against Rel-17/18 CHO signaling volume.

2.2 `[E]` **Measurement-report economy.** How few RSRP/RSRQ reports are needed to
make correct mobility decisions when ephemeris already predicts geometry? Report
suppression trades signaling for decision quality; the frontier is unknown.
→ Outcome: a Pareto front (reports/minute vs wrong-decision rate) per mobility
class, with the ephemeris-only extreme included.

2.3 `[E]` **Group-mobility signaling.** 10 000 UEs in a beam must move together.
Is there a group-level RRC procedure (one broadcast reconfiguration instead of
N unicast ones) that preserves per-UE security context, and what does it cost in
tail latency for the unlucky UEs?
→ Outcome: a group-reconfiguration design with signaling-volume and
tail-interruption measurements vs per-UE CHO.

2.4 `[E]` **Deliberate de-synchronization as a control-plane design principle.**
Staggering procedures (RACH, handover, TAU, paging) across a beam to flatten
signaling peaks. What is the right stagger law, and what is the fairness cost of
being scheduled last?
→ Outcome: a stagger policy plus a peak-to-mean signaling reduction figure and
its worst-case per-UE penalty.

2.5 `[E]` **Timer robustness under long and *varying* RTT.** T300/T310/T311,
RAR windows, and CHO condition validity were dimensioned for fixed delays.
Is there a systematic way to derive the whole timer set from an orbit
specification, and do any two timers become mutually inconsistent at some
altitude?
→ Outcome: a timer-derivation procedure plus an inconsistency map over
(altitude, elevation mask, SCS).

2.6 `[E]` **UE-autonomous mobility.** How much mobility control can be moved into
the UE using only broadcast ephemeris, and what is the price in interference and
load imbalance when the network no longer arbitrates? This is a genuine
architecture question, not a parameter study.
→ Outcome: a network-controlled vs UE-autonomous vs hybrid comparison on
signaling, interruption, and load-imbalance metrics.

2.7 `[E]` **Signaling storms at coverage onset.** A beam sweeping onto a dense
city produces a correlated arrival process unlike anything terrestrial. Can
admission be shaped by broadcast (pre-emptive backoff keyed to predicted beam
arrival) instead of by collision and retry?
→ Outcome: a predictive-access-control mechanism and its access-delay CDF vs
standard backoff under a 10⁵-device onset.

2.8 `[E]` **Registration and tracking-area design for moving cells.** Earth-moving
vs quasi-Earth-fixed cells produce completely different mobility-registration
load. Is there a tracking-area geometry (or a virtual-TA concept) that minimizes
total signaling for a given constellation?
→ Outcome: a TA-design method evaluated on registration events per UE per hour.

2.9 `[E]` **Control-plane transport over a moving mesh.** NGAP/XnAP/F1AP assume
SCTP over a stable path. What happens to association state when the underlying
path re-routes every 90 s, and is an association-migration mechanism needed?
→ Outcome: a characterization of association churn plus a migration design.

2.10 `[E]` **CHO candidate-set economics.** Preparing K candidates costs
signaling and target-side resources; too few candidates causes failure at
geometry surprises. What is the optimal K as a function of prediction confidence,
and should K be adaptive per UE?
→ Outcome: an adaptive-K policy beating fixed K on (signaling × failure rate).

2.11 `[E]` **Signaling integrity under a spoofed or stale ephemeris.** If SIB19
content is wrong (attack or operational error), the whole control plane
mis-decides in a correlated way. Is there a cheap consistency check the UE can
run, and what is the detection latency?
→ Outcome: a detector with a measured false-alarm/detection tradeoff and the
resulting service impact.

2.12 `[?]` **Zero-measurement, schedule-based mobility.** All UEs and satellites
follow a globally published deterministic serving schedule; no measurement
reports, no handover commands. Likely brittle, but the failure modes would
delimit how far predictability can be pushed.
→ Outcome: quantified brittleness (what fraction of UEs are mis-served under
realistic ephemeris error and blockage).

---

## 3. Mobility (open items only)

Trigger comparisons and TTT/HOM sweeps are excluded — they are parameter studies
with known shapes. What remains open is *objective design*, *coupled failures*,
and *who decides*.

3.1 `[R]` **Is handover count the wrong objective?** Effective service time,
QoE-weighted interruption, and per-slice SLA attainment can order algorithms
differently than handover count or ping-pong rate. Which objective actually
correlates with user-visible outcomes?
→ Outcome: a re-ranking of existing algorithms under 4 objectives, showing the
ordering is objective-dependent.

3.2 `[E]` **Coupled service-link and feeder-link switching.** Both switches are
schedulable. Is there a joint schedule that never lets them coincide, and what
does enforcing that constraint cost in capacity or coverage?
→ Outcome: a joint-scheduling formulation plus the measured cost of the
non-coincidence constraint.

3.3 `[E]` **Load-aware vs signal-aware association at constellation scale.**
Choosing the less-loaded satellite instead of the strongest is locally sensible
but globally may oscillate. Does a distributed load-aware association converge,
and under what damping?
→ Outcome: a convergence/oscillation characterization with a stability condition.

3.4 `[E]` **Mobility under double motion.** UE on a fast platform (aircraft,
train, vehicle) inside a moving cell. Are the two mobility processes separable
for decision purposes, or does their interaction create decision regions that
neither model predicts alone?
→ Outcome: identification of interaction-specific failure regions.

3.5 `[E]` **Multi-connectivity as a replacement for handover.** Soft handover via
two satellites eliminates interruption but doubles resource use and needs
coordinated scheduling across spacecraft. Where is the break-even?
→ Outcome: a break-even surface over (interruption sensitivity, load, ISL
coordination delay).

3.6 `[E]` **Inter-operator / inter-constellation mobility.** Handover between two
operators' satellites requires roaming-grade signaling at handover timescales.
Is it architecturally feasible, and what interface is missing?
→ Outcome: a required-interface specification plus a latency feasibility verdict.

3.7 `[E]` **Mobility as an attack surface.** Spoofed measurement reports, forged
SIB19, or a jammer that induces handovers. Can the mobility controller be made
verifiable (cross-check reports against geometry) at acceptable cost?
→ Outcome: a verification mechanism with detection latency and overhead.

3.8 `[E]` **Prediction horizon vs decision quality.** Predictive handover is
usually evaluated at one horizon. How does decision quality degrade with horizon
length, and where does prediction stop paying for itself given ephemeris error,
blockage, and load uncertainty?
→ Outcome: a quality-vs-horizon curve with the useful-horizon boundary named.

3.9 `[E]` **Generalization of learned mobility policies.** Does an RL/GNN policy
trained on one constellation transfer to a different altitude, inclination, or
beam layout, or does it silently memorize geometry?
→ Outcome: a transfer matrix (train-on-A, test-on-B) exposing where learned
policies fail, plus what state representation fixes it.

3.10 `[E]` **Session continuity across an orbit change.** LEO→GEO mid-session:
QoS flows, timers, HARQ/RLC state, and application assumptions all shift by an
order of magnitude. What is the minimum-disruption transition procedure?
→ Outcome: a transition procedure with measured application-visible disruption.

---

## 4. Routing, ISLs, and inter-node interaction

4.1 `[E]` **Routing with known future topology.** The topology is deterministic
minutes ahead. Time-expanded-graph routing is conceptually obvious but its
operational form is not: how far ahead is worth computing, how is the schedule
distributed, and how does it degrade under maneuvers and failures?
→ Outcome: a lookahead-horizon vs stretch/churn tradeoff plus a distribution
mechanism with measured overhead.

4.2 `[E]` **Who computes the path: ground SDN controller, on-board distributed,
or hybrid?** Controller placement and control-loop delay for a 5000-node mesh is
unresolved. The interesting question is the *split*: which decisions must be
on-board and which can tolerate a ground round trip?
→ Outcome: a decision-placement taxonomy validated by measured reaction time and
route quality.

4.3 `[E]` **Routing churn vs transport stability.** Every route change is a
transport-layer insult (RTT jump, reordering). Is there a routing objective that
explicitly penalizes churn, and how much path-length inflation is worth paying
for stability?
→ Outcome: a churn-penalized routing formulation with end-to-end goodput as the
judge, not hop count.

4.4 `[E]` **Slice- and QoS-aware routing over ISLs.** Short path for URLLC, long
path for bulk. At constellation scale this is a multi-commodity problem with a
time-varying graph. Does per-slice routing beat single-path routing enough to
justify the state?
→ Outcome: per-slice vs shared routing on SLA attainment and control-state size.

4.5 `[E]` **Seam and polar-region pathologies.** Counter-rotating planes and
polar convergence break the regular-grid assumptions most routing papers use.
What routing rule handles the seam without a special case, and what is the
residual cost?
→ Outcome: a seam-agnostic rule with the measured penalty vs a special-cased
optimum.

4.6 `[E]` **Gateway-constrained routing.** With few gateways, routing is really
an ingress/egress-selection problem. Is joint gateway selection + path selection
materially better than sequential, and how does it interact with feeder-link
switching?
→ Outcome: joint vs sequential comparison including feeder-switch events.

4.7 `[E]` **Multipath over correlated satellite paths.** ISL paths share
satellites and therefore share failures and congestion. Does multipath still help
once correlation is modelled honestly?
→ Outcome: a correlation-aware multipath evaluation, including the negative
result if it appears.

4.8 `[E]` **Inter-node state exchange budget.** Every distributed mechanism
(routing, load-aware association, congestion control, RIC coordination) wants to
exchange state over ISLs. What is the total inter-node signaling budget, and how
should it be divided among competing consumers?
→ Outcome: an ISL control-overhead accounting with a proposed allocation policy.

4.9 `[E]` **Consensus and consistency in orbit.** Distributed control state
(routing tables, association, slice admission) across a partitionable mesh with
10–50 ms link delays. Which consistency model is actually needed per function —
strong, eventual, or none?
→ Outcome: a per-function consistency requirement table, justified by measured
misbehaviour when the weaker model is used.

4.10 `[E]` **Multicast and broadcast over a moving mesh.** Pushing a software
update to 10⁶ UEs or a model update to 10³ satellites. Tree maintenance under
continuous topology change is unsolved in practice.
→ Outcome: a moving-mesh multicast design with completion-time and overhead
measurements vs unicast.

4.11 `[E]` **In-orbit caching under orbital revisit.** A satellite's user
population changes completely every few minutes, so classic locality is absent
but *predictability* is perfect. What caching policy exploits predictable
population turnover?
→ Outcome: a geometry-aware caching policy vs LRU/LFU on hit rate per stored
byte.

4.12 `[E]` **Does the network layer need to know about the L2 handover?** Or
should routing treat a satellite change as a link flap? Cross-layer notification
vs opacity is a real architectural fork with measurable consequences.
→ Outcome: a comparison of opaque vs notified designs on convergence time and
transport goodput.

---

## 5. Coexistence, interference coordination, spectrum coordination

5.1 `[E]` **Inter-constellation interference coordination without a shared
controller.** Two operators, overlapping bands, no trust, no low-latency
coordination channel. What is the minimal information exchange (ephemeris only?
beam schedules? nothing but statistics?) that yields most of the coordination
gain?
→ Outcome: a coordination-information vs gain curve, identifying the cheapest
useful exchange.

5.2 `[E]` **Spectrum coordination as a control-plane function.** Should band/beam
selection live in the RIC (seconds), the SMO (minutes), or a regulator-facing
database (hours)? The timescale assignment determines what is achievable.
→ Outcome: a timescale-decomposition proposal validated by measured interference
and capacity at each loop speed.

5.3 `[E]` **TN–NTN shared-spectrum uplink aggregation.** Millions of terrestrial
uplinks raise the satellite receiver's noise floor; the satellite's beam raises
the TN uplink's. Both are aggregate, geometry-dependent, and time-varying. What
coordination rule (power caps, exclusion zones, time-sharing) survives contact
with realistic deployment density?
→ Outcome: a rule set with the measured capacity cost on both sides.

5.4 `[E]` **Interference-aware mobility and association.** Choosing the serving
satellite to minimize interference to a third party (feeder link, another
constellation, a passive band user) rather than to maximize own SINR. How much own
performance must be sacrificed?
→ Outcome: a Pareto front between own throughput and third-party protection.

5.5 `[E]` **Protection-zone scheduling.** Radio-astronomy quiet zones, passive
sensing bands, and geographic exclusion. Beam-avoidance schedules are constrained
optimization over a moving footprint; the operational form (how far ahead, how
often re-planned) is unstudied.
→ Outcome: an avoidance-scheduling method with coverage/capacity cost and
compliance proof.

5.6 `[E]` **Dynamic spectrum access with a satellite as a secondary user.** SAS-style
coordination assumes queryable, slow-moving transmitters. A satellite's footprint
crosses jurisdictions in seconds. What does a space-aware spectrum-access system
look like, and what is the query/grant latency budget?
→ Outcome: an architecture plus a latency-feasibility verdict.

5.7 `[E]` **Cross-border and jurisdictional beam management.** One beam, several
regulators, different power limits and licensees. Is per-country beam shaping
achievable at realistic antenna resolution, and what is the coverage loss at
borders?
→ Outcome: a border-aware beam-shaping evaluation with coverage-loss maps.

5.8 `[E]` **Interference detection and attribution.** When SINR drops, is it
fading, another constellation, a terrestrial user, or a jammer? Attribution from
in-band KPIs alone is an open inference problem with direct operational value.
→ Outcome: a classifier with confusion matrix on labelled simulated causes.

5.9 `[E]` **Coordination under strategic behaviour.** Operators have incentives to
under-report and over-claim. Does any coordination scheme remain effective when
participants are self-interested rather than cooperative?
→ Outcome: a mechanism-design analysis with a simulated misreporting adversary.

5.10 `[E]` **Full-frequency-reuse feeder/user links.** Reusing the same band for
feeder and user links requires strong self-interference handling and careful
geometry. Is the capacity gain real once realistic isolation is modelled?
→ Outcome: a net-capacity verdict with the isolation requirement stated in dB.

---

## 6. Core-network involvement

6.1 `[E]` **How much core belongs in orbit?** The interesting question is not
"can a UPF fly" but *which* NF placement minimizes total system cost subject to
session-continuity and regulatory constraints. AMF, SMF, UPF, PCF, NRF, UDM each
have different tolerance to intermittency.
→ Outcome: a per-NF placement recommendation with the binding constraint named
for each.

6.2 `[E]` **Session continuity across UPF relocation caused by orbital motion.**
Relocation is triggered by geometry, not by user mobility — a case 3GPP did not
design for. What is the minimum-disruption relocation procedure, and how often
must it fire?
→ Outcome: a relocation procedure with measured application-visible disruption
and a relocation-rate model.

6.3 `[E]` **Control-plane/user-plane split across a moving link.** With the CP on
the ground and the UP in orbit (or vice versa), every procedure crosses the
feeder link. Which procedures are latency-critical enough to force co-location?
→ Outcome: a procedure-by-procedure co-location requirement table.

6.4 `[E]` **PDU-session anchoring for a cell that lives 3 minutes.** Anchor
stability vs path optimality is a direct tension. Is there an anchoring policy
keyed to predicted user dwell rather than to current serving cell?
→ Outcome: a dwell-aware anchoring policy vs standard anchoring on path stretch
and relocation count.

6.5 `[E]` **Regulatory and jurisdictional data paths.** Lawful interception,
data residency, and emergency-call routing when the UPF is in orbit and the
footprint crosses borders. Is a compliant design possible without forcing all
traffic to the ground?
→ Outcome: a compliance-preserving architecture with the traffic penalty
quantified, or a demonstrated impossibility.

6.6 `[E]` **NWDAF with stale, sampled, intermittent input.** Analytics collected
over a feeder link that opens and closes. How stale can input be before
analytics-driven decisions become worse than static policy?
→ Outcome: a staleness-tolerance threshold per analytics type.

6.7 `[E]` **Multi-operator core sharing over one satellite RAN.** MOCN/MORAN in
space with per-operator policy, charging, and isolation. What isolation guarantees
can actually be offered when the shared resource is a power-limited payload?
→ Outcome: an isolation-guarantee statement with measured cross-operator
interference of policies.

6.8 `[E]` **Emergency-service anchoring under continuous gNB change.** IMS
emergency sessions assume a stable serving node and a locatable caller. Both
assumptions break. What is the minimal fix?
→ Outcome: a procedure that meets location and continuity requirements, with
measured success rate.

6.9 `[E]` **Charging and policy enforcement with an orbital UPF.** Usage reporting
over an intermittent link, quota enforcement with delayed feedback. How much
revenue leakage or over-blocking does the delay cause?
→ Outcome: a quantified leakage/over-blocking tradeoff and a mitigating design.

6.10 `[E]` **Core-network signaling amplification from orbital mobility.** Each
satellite change may touch AMF, SMF, and UPF. What is the amplification factor
from one radio event to N core events, and which events can be suppressed?
→ Outcome: an amplification measurement plus a suppression proposal.

---

## 7. OAM: operation, administration, maintenance

Under-represented in the NTN literature and directly valuable — the space segment
is unreachable, partially observable, and continuously moving.

7.1 `[E]` **Observability under an intermittent management plane.** Telemetry from
a satellite is available only when a feeder link is up. What is the minimal
telemetry schema and sampling schedule that still supports fault diagnosis, and
how much diagnostic power is lost per byte saved?
→ Outcome: a telemetry-budget vs diagnosability curve.

7.2 `[E]` **Fault localization across the space/ground boundary.** A KPI
degradation could be payload, feeder link, service link, gateway, core, or
weather. Automated root-cause attribution with partial observability is an open
inference problem with real operational value.
→ Outcome: a root-cause classifier evaluated on injected faults, reporting
attribution accuracy per fault class.

7.3 `[E]` **Software and configuration lifecycle for 5000 unreachable nodes.**
Staged rollout, canary selection (which satellites?), rollback with a
30-minute-per-orbit contact window, and version skew across the mesh. What
rollout policy bounds blast radius while completing in acceptable time?
→ Outcome: a rollout policy with completion-time vs blast-radius curves.

7.4 `[E]` **Configuration consistency and drift.** Version skew between satellites
that must interoperate over ISLs and hand over UEs to each other. How is
compatibility guaranteed, and what does a skew-induced failure look like?
→ Outcome: a compatibility-management scheme plus a demonstrated skew failure
mode.

7.5 `[E]` **Performance-management data reduction.** TS 28.552 counters × 5000
nodes × per-beam granularity over a capacity-precious feeder link. What
aggregation preserves the ability to detect the anomalies operators care about?
→ Outcome: an aggregation scheme with measured anomaly-detection retention.

7.6 `[E]` **Predictive maintenance from network KPIs.** Can payload degradation
(amplifier aging, thermal issues, partial array failure) be detected from
communication-plane KPIs before it becomes a service outage?
→ Outcome: a detector with lead time and false-alarm rate on injected
degradation trajectories.

7.7 `[E]` **Automated healing with a long control loop.** Self-healing actions
(beam reconfiguration, traffic steering, node isolation) with a management loop
that may be minutes long. Which healing actions are safe to automate at which
loop delay?
→ Outcome: an automation-safety classification with demonstrated instability for
the unsafe cases.

7.8 `[E]` **Intent-based management for a moving network.** "Maintain URLLC p99
below 50 ms over region R" decomposed into policies across satellites that each
serve R for 3 minutes. Intent decomposition under handoff of responsibility is
unaddressed.
→ Outcome: an intent-decomposition mechanism with SLA attainment across
responsibility handoffs.

7.9 `[E]` **Digital twin as an operational tool, not a demo.** What twin fidelity
and refresh rate is required before a twin-recommended action is trustworthy
enough to execute automatically?
→ Outcome: a fidelity-vs-trust threshold with measured cost of acting on a
too-coarse twin.

7.10 `[E]` **Cross-domain OAM.** Space segment, gateways, terrestrial RAN, and
core each have their own management stack. Where do end-to-end SLAs actually
break, and what minimal cross-domain interface is needed to see it?
→ Outcome: an interface proposal validated by an SLA violation that is invisible
to any single domain.

7.11 `[E]` **Chaos engineering for NTN.** Systematic fault injection at every
layer (payload, ISL, feeder, gateway, core, RIC) to discover emergent failure
chains rather than testing known ones.
→ Outcome: a fault-injection harness plus a catalogue of discovered
multi-layer failure chains.

---

## 8. AI techniques and features inside the satellite network

Excluded: "apply RL to X" for its own sake. Kept: items where the learning
problem has a structure specific to NTN.

8.1 `[E]` **Exploiting determinism: does learning even help where physics is
predictable?** Geometry is known; only load, fading, and demand are stochastic.
A rigorous decomposition of how much of a learned policy's gain comes from
modelling the stochastic part vs re-learning geometry would discipline the whole
field.
→ Outcome: an ablation isolating the learnable-beyond-geometry gain; a small
number would be a valuable negative result.

8.2 `[E]` **Generalization across constellations as the primary metric.** Policies
are usually trained and tested on one geometry. Propose transfer as the headline
metric and find state representations (relative geometry, invariants) that
transfer.
→ Outcome: a transfer benchmark plus a representation that survives it.

8.3 `[E]` **Learning under a moving, partially observable control point.** The
agent's own observation window changes as satellites move; the agent may hand off
to a different physical node mid-episode. Standard RL assumes neither.
→ Outcome: a formulation (and algorithm) for agent-handoff continuity, with
measured cost of naive handoff.

8.4 `[E]` **Distributed / federated learning over the constellation itself.** The
training substrate is the network being optimized: aggregation delay depends on
the topology the model is trying to improve. Does this coupling destabilize
training?
→ Outcome: a stability analysis and a demonstrated instability (or proof of
robustness) under co-designed topology/training.

8.5 `[E]` **Inference under a hard on-board budget.** Accuracy vs latency vs
energy vs radiation-tolerance for on-board models. What model class fits inside a
per-decision millijoule and millisecond budget, and how much accuracy is lost?
→ Outcome: a budget-constrained accuracy frontier, tied to the actual control
loop deadlines.

8.6 `[E]` **Multi-agent conflict when every loop is learned.** Mobility, beam,
slice, routing, and energy agents acting on shared resources. Does one joint agent
beat four specialized agents once coordination cost is charged, and can conflicts
be detected before they are executed?
→ Outcome: joint vs federated-agent comparison plus a pre-execution conflict
detector.

8.7 `[E]` **Safe exploration on a live network.** No operator will allow random
exploration in orbit. What is the right shielding architecture (twin-based
pre-validation, action masking, conservative policy improvement) and what does it
cost in learning speed?
→ Outcome: a safety-shielded learning setup with the measured learning-speed
penalty.

8.8 `[E]` **Learned models as a substitute for signaling.** If a model predicts
what a report would have said, the report need not be sent. How much control-plane
traffic can be replaced by shared prediction, and what happens when the two ends'
models diverge?
→ Outcome: a prediction-for-signaling exchange rate plus a divergence-detection
mechanism.

8.9 `[E]` **Anomaly detection with no labels and non-stationary geometry.** Every
KPI is non-stationary by construction (elevation drives everything). Distinguishing
anomaly from expected geometric variation is the actual problem.
→ Outcome: a geometry-conditioned anomaly detector with false-alarm rates over a
full orbit.

8.10 `[E]` **Foundation-model-style pretraining on network telemetry.** Is there
enough structure across constellations/scenarios that a single pretrained model
serves many control tasks, or is the domain too heterogeneous?
→ Outcome: a pretrain-then-adapt evaluation across ≥3 tasks against per-task
baselines.

8.11 `[E]` **LLM-based network operations.** Using a language model for
configuration synthesis, intent translation, log/root-cause explanation, or
policy generation. Open question: what verification wrapper makes this safe when
the target is a network you cannot physically reach?
→ Outcome: a verified-generation pipeline with a measured rate of caught-vs-missed
unsafe outputs.

8.12 `[E]` **Learned surrogates for expensive channel/geometry models.** Fast
surrogates (trained on ray-traced or high-fidelity output) inside the control
loop. Where does surrogate error change a control decision rather than just a
metric?
→ Outcome: a decision-flip analysis, not just a regression-error figure.

---

## 9. Satellite networks as infrastructure for AI services (LLM, multimodal, token traffic)

A traffic class that did not exist when NTN requirements were written. Token
streaming has a distinctive shape: tiny bursty uplink prompts, long-lived
low-rate downlink streams, extreme sensitivity to first-token latency, and
tolerance to jitter *after* the stream starts. Nobody has characterized how that
interacts with orbital mobility.

9.1 `[E]` **A traffic model and QoE metric for token streams over NTN.** Existing
5QIs and QoE models do not describe time-to-first-token, inter-token latency
distribution, and stall perception. Without this, every scheduling result for AI
traffic is unanchored.
→ Outcome: a published token-stream traffic model + QoE metric, implemented as a
traffic generator, with a mapping to (or a case for a new) 5QI.

9.2 `[E]` **Time-to-first-token across a handover.** A handover during the prefill
phase versus during decode has very different user impact. Should the scheduler
protect the prefill window specifically, and can handover be deferred a few
hundred milliseconds to protect it?
→ Outcome: a phase-aware protection mechanism with measured TTFT tail improvement
and its cost to other traffic.

9.3 `[E]` **Is token streaming better served by a longer, stabler path?** A
2000-token response lives 30+ seconds — longer than a satellite dwell. Choosing a
higher-latency but stable path (GEO/MEO) may beat a low-latency LEO path that
hands over three times. Where is the crossover?
→ Outcome: an orbit-selection rule per response length and interactivity class.

9.4 `[E]` **Prefill/decode split placement.** Prefill is compute-heavy and
bandwidth-heavy; decode is light and long. Splitting them across UE / satellite
edge / ground cloud is a placement problem specific to this workload.
→ Outcome: a placement policy with measured TTFT and total energy per request.

9.5 `[E]` **Multimodal uplink asymmetry.** Image/video/audio prompts invert the
traditional NTN asymmetry: a power-limited handheld must push megabytes up.
What uplink strategy (progressive encoding, on-device pre-summarization,
semantic compression) makes multimodal AI usable on a direct-to-device link?
→ Outcome: a strategy comparison on task accuracy per uplink joule and per uplink
byte.

9.6 `[E]` **Task-accuracy-aware compression instead of rate-distortion.** For an
AI consumer, the right objective is downstream task accuracy per bit, not PSNR.
On a scarce NTN uplink the gap could be large.
→ Outcome: an accuracy-per-bit curve vs conventional codecs on a real task.

9.7 `[E]` **Speculative decoding across the satellite link.** A small model on the
UE or on-board proposes tokens; a large ground model verifies. The verification
round trip is exactly one NTN RTT — a natural fit or a natural disaster.
→ Outcome: a feasibility verdict with acceptance-rate-vs-RTT analysis and measured
effective token rate.

9.8 `[E]` **KV-cache placement and migration under orbital mobility.** If
inference state lives at a satellite edge and the satellite leaves, the state must
migrate or be recomputed. Cache size vs migration bandwidth vs recompute cost is a
clean, unsolved tradeoff.
→ Outcome: a migrate-vs-recompute policy with measured stall time per response.

9.9 `[E]` **Agentic traffic: many small dependent round trips.** Tool-calling
agents generate chains of small request/response pairs, so total latency is
N × RTT. Can chains be collapsed (batching, on-board tool execution, prefetching
likely tool calls) to make agents viable over NTN?
→ Outcome: a chain-collapsing mechanism with end-to-end task-completion-time
reduction.

9.10 `[E]` **Fairness between token streams and bulk traffic.** Long-lived low-rate
streams are exactly what proportional-fair schedulers mishandle. Does the
scheduler need a stream-aware class, and what does it cost eMBB?
→ Outcome: a scheduler modification with a fairness/QoE tradeoff figure.

9.11 `[E]` **On-board inference vs on-board relay: when is compute cheaper than
bandwidth?** For a given model size, energy budget, and downlink cost, compute in
orbit or forward to ground? This is the concrete decision an operator would face.
→ Outcome: a break-even surface over (model size, request rate, downlink cost,
power budget).

9.12 `[E]` **Federated / on-device personalization over intermittent NTN.** Model
update exchange for devices with a 90-minute revisit and a tiny energy budget.
What update compression and scheduling makes a round complete before the model is
stale?
→ Outcome: a round-completion-time model plus an update-scheduling policy.

9.13 `[?]` **Semantic/goal-oriented transmission for AI consumers.** If the
receiver is a model rather than a human, transmit representations, not signals.
Frequently proposed, rarely measured against a strong conventional baseline.
→ Outcome: an honest comparison against strong compression + conventional
transport; publish it even if the semantic scheme loses.

---

## 10. Space and orbital data centres

Now a real deployment race (Project Suncatcher, Starcloud, multiple large FCC
filings in 2026), and almost entirely unstudied from a *networking* standpoint.
The interesting questions are network questions, not chip questions.

10.1 `[E]` **The intra-cluster network is the bottleneck, not the compute.**
Collective operations (all-reduce, all-to-all) over free-space optical links
between formation-flying satellites, with distances and pointing that vary
continuously. What collective algorithms and topologies survive a link matrix
that changes every second?
→ Outcome: a topology/collective co-design with measured effective bandwidth vs a
terrestrial fat-tree baseline.

10.2 `[E]` **Job placement under eclipse and thermal cycling.** Power and cooling
capacity vary over the orbit. Scheduling long training jobs against a periodic
power/thermal envelope is a new scheduling problem with a hard physical constraint.
→ Outcome: an orbit-aware job scheduler with measured makespan and thermal
violation rate vs a power-oblivious baseline.

10.3 `[E]` **Checkpointing strategy when nodes are periodically unreachable and
radiation-prone.** Checkpoint frequency vs downlink cost vs recompute cost, with
SEU-induced silent corruption in the mix.
→ Outcome: an optimal-checkpoint-interval model validated against injected
failures.

10.4 `[E]` **Ground–orbit data movement as the real cost.** Training data ingress
and result egress over feeder links with weather-dependent capacity. Is the
orbital DC only viable for workloads whose data is already in space (Earth
observation), and can that be stated as a quantitative rule?
→ Outcome: a data-gravity criterion: bytes-per-FLOP threshold above which orbital
compute never pays.

10.5 `[E]` **Does the orbital DC share the network with the comms constellation, or
is it separate?** If shared, AI workloads and user traffic contend for the same
optical links and power. Which sharing policy protects user SLAs?
→ Outcome: a sharing-policy evaluation with user-SLA impact per unit of compute
throughput.

10.6 `[E]` **Latency-tolerant vs latency-critical partitioning of the AI stack.**
Training (tolerant) in orbit, inference (critical) on the ground, or the reverse
for Earth-observation inference. A principled partitioning rule is missing.
→ Outcome: a partitioning rule with worked examples for 3 workload families.

10.7 `[E]` **Orbital DC as a tier in the NTN service architecture.** If compute is
already in orbit, the satellite RAN gains a local cloud. Does that change UPF/MEC
placement conclusions from Section 6, and by how much?
→ Outcome: a re-run of placement studies with an orbital-compute tier available.

10.8 `[E]` **Failure domains and blast radius in orbit.** Terrestrial DCs use
racks, rows, and availability zones. What is the equivalent unit in a formation,
and how should replication be spread across orbital planes?
→ Outcome: a failure-domain model plus a replication policy under
plane-correlated failure.

10.9 `[E]` **Congestion control inside an orbital fabric.** Datacentre congestion
control (DCQCN, HPCC, Swift) assumes microsecond RTTs and stable topology. Both
assumptions fail. What does an orbital-fabric congestion control look like?
→ Outcome: an adapted protocol with measured incast performance vs terrestrial DC
CC.

10.10 `[E]` **Security and multi-tenancy in an orbital DC.** Tenant isolation with
no physical access, shared optical fabric, and long management loops.
→ Outcome: an isolation architecture with a stated threat model and measured
side-channel exposure.

10.11 `[?]` **Compute-follows-sun scheduling.** Migrate work to satellites
currently in full sunlight. Attractive on paper; migration bandwidth probably
kills it. Worth a definite answer.
→ Outcome: a quantified verdict including migration cost, i.e. the conditions (if
any) under which it wins.

10.12 `[?]` **Cislunar extension.** Compute or relay nodes at 1.3 s one-way delay
as a stress case for every protocol above.
→ Outcome: identification of which mechanisms break first as delay grows by 3
orders of magnitude.

---

## 11. UE energy saving

The NTN-specific twist: the UE must know where it is and where the satellite is,
so it pays an energy cost that terrestrial UEs never pay — GNSS fixes and
ephemeris processing — *before* it pays for radio.

11.1 `[E]` **Total energy accounting including GNSS and ephemeris computation.**
Almost all NTN power-saving work counts radio energy only. A handheld or IoT
device also pays for GNSS acquisition/tracking and SGP4-style propagation. What
is the true split, and does it change which power-saving feature matters most?
→ Outcome: a per-component energy budget (GNSS / position computation / SIB
reading / RRC / data) across device classes; identify the dominant term per class.

11.2 `[E]` **GNSS duty-cycling policy.** How long can a UE coast on dead reckoning
or a stale fix before TA and cell-selection errors become service-affecting? The
tradeoff (GNSS sleep duration vs access failure rate) is device-visible and
unstudied at system level.
→ Outcome: a GNSS wake-up policy with a measured (energy saved, access failure
rate) frontier per mobility class.

11.3 `[E]` **Ephemeris-cache validity vs recomputation energy.** A UE can cache
ephemeris and predict passes for hours, trading accuracy for energy. What is the
optimal refresh policy, and how does it degrade with orbit-determination error and
maneuvers?
→ Outcome: a refresh policy with an energy-vs-prediction-error curve including
maneuver events.

11.4 `[E]` **Position-computation cost on constrained hardware.** SGP4 propagation
and geometry math on a RedCap/NB-IoT-class MCU is not free. Is a lower-order
propagator or a network-provided precomputed schedule cheaper overall, once the
extra signaling to deliver it is counted?
→ Outcome: a compute-vs-signaling comparison in joules per served pass.

11.5 `[E]` **Deterministic sleep: can idle-mode scanning be eliminated entirely?**
If the UE knows the constellation and its own position, wake-up can be scheduled
exactly. What residual scanning is unavoidable (blockage, maneuvers, operator
changes), and how much energy does the deterministic mode actually save?
→ Outcome: a zero-scan idle-mode design with the measured residual scan rate and
net saving.

11.6 `[E]` **DRX design for a delay that is known but large.** NTN-DRX inherits a
terrestrial structure. Should on-durations be aligned to *pass geometry* (dense
near max elevation, sparse near horizon) rather than uniformly spaced?
→ Outcome: a geometry-shaped DRX pattern vs uniform DRX on (latency, energy) at
equal reachability.

11.7 `[E]` **Three-way frontier: energy, paging latency, reachability.** Usually
studied pairwise. The full surface for NTN — where a missed paging occasion may
mean waiting for the next pass — has qualitatively different shape.
→ Outcome: the 3-D frontier with the NTN-specific cliff identified.

11.8 `[E]` **Wake-up signals / low-power receivers in NTN.** LP-WUS (Rel-19)
promises large savings terrestrially. Does the benefit survive a link where the
wake-up signal itself is power-limited and Doppler-shifted?
→ Outcome: an LP-WUS-in-NTN feasibility verdict with link-budget and energy
numbers.

11.9 `[E]` **Energy per successfully delivered report under discontinuous
coverage.** For IoT, the right metric is joules per delivered message, not mA in
idle. Access strategy (EDT, preconfigured resources, store-and-forward, retry
policy) dominates.
→ Outcome: a joules-per-delivered-message comparison across access strategies at
several revisit intervals.

11.10 `[E]` **Coverage-gap assistance information: is it worth its signaling?**
Telling the UE when to wake costs broadcast/dedicated signaling. Net system-level
benefit (UE energy saved minus network signaling energy and capacity) is not
established.
→ Outcome: a net-benefit calculation including the network-side cost.

11.11 `[E]` **Energy-optimal handover participation.** Measuring and reporting for
mobility costs the UE energy. Can a UE with a battery constraint negotiate reduced
mobility participation, and what does the network lose?
→ Outcome: a negotiated-participation mechanism with per-side cost measurements.

11.12 `[E]` **Energy-aware scheduling from the network side.** The gNB can shape
UE energy by grant timing (bundling transmissions, aligning to DRX, avoiding
low-elevation high-power periods). How much UE battery can the *network* save
without a UE change?
→ Outcome: an energy-aware scheduler with measured UE-side savings at equal
throughput.

11.13 `[E]` **Uplink power strategy over a pass.** Transmitting at low elevation
costs far more energy per bit. Should a delay-tolerant UE simply wait for high
elevation, and what delay does that buy?
→ Outcome: an elevation-deferred transmission policy with an
(energy saved, added delay) curve.

---

## 12. Terrestrial-network energy saving via NTN offload

The inverse direction, and much less studied than the coverage argument: use the
satellite layer so terrestrial sites can sleep. Mobile networks consume roughly
1 % of global electricity and energy is 20–40 % of operator OPEX, so the prize is
real — but the accounting must include the satellite's energy, or the result is
meaningless.

12.1 `[E]` **Honest end-to-end energy accounting for offload.** Does moving traffic
from a terrestrial cell to a satellite reduce *total* system energy, counting
payload power, feeder link, gateway, and amortized launch? The literature usually
counts only the RAN side.
→ Outcome: a full-system energy model producing the conditions (traffic level,
cell type, orbit) under which offload is net-positive — including the regions
where it is net-negative.

12.2 `[E]` **Night-time / low-traffic carrier shutdown with an NTN safety net.**
Terrestrial capacity layers sleep; the satellite guarantees coverage for the
residual users. What is the maximum sleep depth (carrier, cell, site) that still
meets coverage and emergency-access obligations?
→ Outcome: a sleep-depth policy with a coverage/accessibility guarantee and
measured energy saved.

12.3 `[E]` **Which users must stay on the terrestrial layer?** Offload is only
viable if the residual population's traffic fits satellite capacity. What selection
rule (traffic class, device class, location) maximizes sleep opportunity subject to
satellite capacity?
→ Outcome: a user-selection rule with a sleep-hours-per-site figure at fixed QoS.

12.4 `[E]` **Wake-up latency as the binding constraint.** Deep sleep modes take
seconds to minutes to exit. If demand returns while traffic is on the satellite,
can the terrestrial layer wake in time, and does predictive wake-up (traffic
forecasting) close the gap?
→ Outcome: a predictive wake-up controller with measured SLA violations vs
reactive wake-up.

12.5 `[E]` **Satellite capacity as a shared, contended sleep enabler.** If many
terrestrial operators or many sites in a region all lean on the same satellite
capacity to sleep, they contend. Does the offload benefit collapse at scale?
→ Outcome: a scaling analysis showing per-site savings as a function of how many
sites in the beam are doing the same thing.

12.6 `[E]` **Rural site economics: satellite backhaul or satellite access?** For a
sparse rural site, is it better to sleep the site and serve users directly from
space, or keep the site and use NTN backhaul? The answer likely depends on user
density and device capability.
→ Outcome: a decision boundary in (user density, device mix) space.

12.7 `[E]` **Energy-saving xApp/rApp with a space option.** RIC-driven sleep
decisions where one available action is "offload to satellite". Existing sleep
xApps have no such action. Does adding it change the achievable savings materially?
→ Outcome: an extended action space with measured additional savings and any new
SLA risk.

12.8 `[E]` **Interaction of energy saving with mobility and interference.** Sleeping
cells change the handover graph and the interference field, potentially causing
more signaling and worse SINR elsewhere. Is the energy saving eroded by second-order
effects?
→ Outcome: a net-saving measurement that includes mobility and interference
side-effects.

12.9 `[E]` **Carbon- vs energy-optimal offload.** Grid carbon intensity varies by
time and place; the satellite runs on solar. Optimizing carbon rather than joules
may invert some decisions.
→ Outcome: a carbon-aware offload policy compared against an energy-optimal one,
showing where they disagree.

12.10 `[E]` **HAPS as an intermediate sleep enabler.** A HAPS "hypercell" can cover
a metro area while terrestrial capacity layers sleep, at far lower path loss than
LEO. Where does HAPS beat both LEO offload and staying awake?
→ Outcome: a three-way comparison with the region of dominance for each option.

12.11 `[E]` **Energy-saving-aware admission and traffic shaping.** Delay-tolerant
traffic could be deliberately deferred (or advanced) so that sleep windows are
longer and contiguous. How much is fragmentation of sleep windows costing?
→ Outcome: a sleep-window-consolidation scheduler with the measured gain from
contiguity alone.

12.12 `[?]` **Does the satellite layer ever *increase* total energy despite
appearing greener?** A deliberately adversarial framing of 12.1 — find and
document the regimes where NTN offload is an energy anti-pattern, since that is
the result least likely to be published by anyone else.
→ Outcome: a named set of anti-pattern regimes with numbers.

---

## 13. Cross-cutting enablers (kept only where they are research, not chores)

13.1 `[E]` **What must a network simulator model before NTN conclusions are
trustworthy?** An abstraction-fidelity study: which simplifications (static-within-TTI
geometry, ideal ephemeris, single-beam interference, opaque routing) actually flip
published conclusions?
→ Outcome: a ranked list of simplifications by decision-flip impact — directly
useful to every other item here.

13.2 `[E]` **Joint vs separate optimization across control loops.** Beam, mobility,
routing, slicing, and energy loops are studied separately and deployed together.
Is there a measurable interaction penalty, and which pairs of loops are the worst
offenders?
→ Outcome: an interaction matrix identifying the pairs that must be co-designed.

13.3 `[E]` **Metric design for a moving network.** Averages hide everything in NTN
because every KPI is elevation-conditioned. What is the right conditioning/reporting
convention so results are comparable across studies?
→ Outcome: a proposed reporting convention plus a demonstration of two studies
that appear to disagree only because of conditioning.

13.4 `[E]` **Benchmark suite for NTN control problems.** Fixed scenarios, fixed
seeds, fixed baselines, and a leaderboard for mobility / routing / scheduling /
energy decisions, so learned and heuristic methods can be compared at all.
→ Outcome: a released benchmark with reference baselines and at least one result
that overturns an informal community belief.

---

## Priority hints

Highest expected value given what already exists in this toolkit and what is
absent from the literature:

- **§12 (TN energy saving via NTN offload)** — the honest full-system accounting
  in 12.1 and the anti-pattern framing in 12.12 are under-served and immediately
  publishable; the toolkit already has TN+NTN, slicing, and a RIC to host the
  decision.
- **§9 (AI/token traffic over NTN)** — 9.1 (traffic model + QoE metric) is a
  prerequisite for everyone else's work and cheap to do first with `ntn-traffic`.
- **§7 (OAM)** — 7.2 fault attribution and 7.3 rollout policy are operationally
  valuable and almost unclaimed.
- **§1 (L2 stacks)** — 1.1 ephemeris-driven timers and 1.4 PDCP-vs-route-reordering
  are concrete, mechanism-level, and land in a standards-relevant venue.
- **§10 (orbital data centres)** — 10.1 and 10.4 are network questions in a field
  currently dominated by hardware and thermal papers; timing is favourable.
- **§8.1** (does learning help where physics is deterministic) — a strong negative
  result here would be more valuable than another RL-beats-baseline paper.
