# ns3 non-terrestrial networks (NTN) simulation brainstorming

- Altitude: low earth orbit (LEO) first, but expand to multi-orbit (LEO, MEO, GEO, HAPS and terrestrial networks (TN))

Simulation scenario specturm:
- 1 satellite - 1 UE access link simulation (doppler shift, timing advance, pre-/post-compensation, path loss)
- Access link congestion due to large number of UEs in a spot beam
- inter-satelite handover (control plane signaling optmization, data interruption time and handover execution reliability)
- TN-NTN coexistence (satellite spot beam management for interference avoidance)
- TN-NTN spectrum sharing
- multi-orbit UE/service offloading
- multi-orbit sensing, hierarchical operation
- multi-layer mega constellation routing

---

# Divergent dump (2026-07-31)

Rules for this section: quantity over quality, no filtering, no self-censoring.
Bad, redundant, half-formed and outright silly ideas are kept on purpose so they
can be recombined later. Rough feasibility tags against the current toolkit:
`[R]` runnable today with shipped modules · `[E]` needs an extension/new model ·
`[X]` needs a genuinely new subsystem or external tool · `[?]` speculative,
may not even be a well-posed question.

Existing coverage to build on (from `contrib/`): `ntn-constellation` (SGP4/TLE/ISL),
`ntn-rrc` (TA/SIB19/DRX/UE-loc), `ntn-cho` (CHO + 7 mobility classes),
`ntn-slice` (TS 23.501), `ntn-sagin` (HAPS/UAV/A2G), `ntn-v2x` (SUMO),
`oran-ntn` + `flexric-bridge` (E2/xApps/RIC tiers), `thz-ntn`, `ntn-sionna` (RT),
`ns3-ai-ntn` (Gymnasium/SB3/PyG), `ntn-traffic` (real NR NTN cell + KPM),
`ntn-fapi` (SCF-222), `ntn-observability`, `satellite` (SNS3), `nr`, `mmwave`.

---

## A. Single-link and PHY fundamentals (the "microscope" scenarios)

1. `[R]` 1-sat / 1-UE full LEO pass: elevation, slant range, FSPL, Doppler, Doppler rate, TA, all logged per slot from horizon to horizon.
2. `[R]` Doppler pre-compensation residual sweep: compensate at gNB only / UE only / both / neither; measure residual CFO vs SCS.
3. `[R]` Doppler-rate (2nd-order) effect: does linear pre-comp suffice at 600 km, or is the rate term dominant near max elevation?
4. `[R]` TA granularity study: quantize TA to TS 38.213 steps and measure the resulting timing error vs SCS/CP length.
5. `[E]` TA command staleness: SIB19 ephemeris refresh period vs TA error growth; find the max SIB19 period per altitude.
6. `[R]` Compare closed-form TR 38.811 path loss vs Sionna RT ray-traced PL over the same pass (already partly shipped — extend to urban canyon + tree canopy).
7. `[E]` CP overrun scenario: deliberately break the delay spread + timing error budget and watch BLER explode; map the failure boundary.
8. `[E]` SCS selection study: 15/30/60/120 kHz vs Doppler at S-band and Ka-band; produce the "which numerology survives" map.
9. `[E]` Phase-noise-limited link at Ka/Q/V band vs S-band for the same geometry.
10. `[R]` Rain-fade time series (ITU-R P.618) on a Ka feeder link during a pass; measure ACM/DVB-S2X-style adaptation lag.
11. `[E]` Scintillation (ionospheric) at low elevation and high latitude; equatorial anomaly vs auroral zone.
12. `[E]` Faraday rotation / polarization mismatch loss as a function of frequency and geomagnetic latitude.
13. `[E]` Multipath on the ground side only (satellite side is LOS): sea-surface reflection for maritime, roof reflection for urban.
14. `[R]` Loo / Corazza / Markov fading state comparison (SNS3 already has Loo + Markov) — which model changes conclusions?
15. `[E]` Antenna pattern realism: Bessel-taper aperture vs 3GPP TR 38.811 Section 6.4.1 pattern vs measured Starlink-like pattern.
16. `[E]` UE antenna class sweep: handheld 0 dBi omni vs VSAT 39 dBi dish vs IoT chip antenna, same orbit, same beam.
17. `[E]` Polarization reuse (LHCP/RHCP) between adjacent beams; XPD-limited SINR.
18. `[E]` Feeder-link vs service-link asymmetry: what breaks first as the gateway goes to low elevation?
19. `[R]` Link budget calibration against TR 38.821 Set-1 to Set-5 (Set-1 shipped; add the rest as a matrix).
20. `[E]` Uplink power-limited handheld: PRACH coverage vs elevation, with realistic 23 dBm PA and body loss.
21. `[E]` Uplink coverage enhancement stack: repetitions, TBS scaling, DMRS bundling, PUSCH slot aggregation — ablation study.
22. `[E]` Nonlinear payload amplifier: HPA AM/AM + AM/PM distortion, multi-carrier IMD in a transparent payload.
23. `[?]` Deliberately mismatched Doppler pre-comp per beam edge (one value for the whole beam) — how bad is beam-center-only compensation for a 500 km beam?
24. `[E]` Group delay / dispersion across a 400 MHz Ka carrier through a bent-pipe transponder.
25. `[E]` Satellite motion within one slot/symbol (intra-slot Doppler drift) — is the "static within TTI" assumption safe at 120 kHz?
26. `[X]` OTFS / AFDM / OCDM waveform comparison over the LEO channel (recent literature says AFDM > OTFS > OCDM in TDL-B/C) — needs a new PHY abstraction.
27. `[?]` Zadoff-Chu root reuse collisions in a 500 km beam with 10 000 UEs.
28. `[E]` Frequency offset from UE oscillator drift stacked on top of satellite Doppler; cheap crystal vs TCXO vs GNSS-locked.
29. `[E]` Downlink synchronization signal (SSB) detection probability vs Doppler and SNR at cell edge.
30. `[?]` What if the UE has no GNSS at all (GNSS-denied)? Blind TA acquisition search-space cost.

## B. Random access, initial access, and idle-mode

31. `[E]` PRACH preamble collision study in a wide beam: 4-step vs 2-step RACH under 5 ms one-way delay.
32. `[E]` RAR window sizing for LEO/MEO/GEO: the "ra-ResponseWindow must exceed RTT" constraint made measurable.
33. `[E]` Contention-based EDT (Rel-19 IoT-NTN) vs legacy RACH: energy, access completion time, spectral efficiency (mirrors the DLR/Sateliot result).
34. `[E]` Massive simultaneous RACH after a beam sweeps onto a dense city — "coverage arrival storm".
35. `[E]` RACH-less handover in NTN: feasible when TA is predictable from ephemeris?
36. `[E]` Paging over a moving cell: how many tracking areas does a UE cross per hour, and what is the paging amplification factor?
37. `[E]` Earth-moving cells vs quasi-Earth-fixed cells: registration/TAU signaling load comparison.
38. `[E]` Cell (re)selection thrash in idle mode with 3 overlapping constellations visible.
39. `[E]` PLMN selection with 4 satellite operators visible; UE scanning energy cost.
40. `[?]` Deliberate RACH backoff randomization by latitude to de-correlate arrival storms.
41. `[E]` SIB19 acquisition delay as a startup latency component; cold-start time-to-first-byte for a handheld.
42. `[E]` Initial access under partial ephemeris (UE has stale TLE, e.g. 24 h old) — position error → TA error → access failure rate.
43. `[E]` NTN-DRX cycle vs paging latency vs battery life 3-way tradeoff surface.
44. `[E]` eDRX + PSM for direct-to-satellite IoT with 90-minute revisit; wake-up alignment to predicted pass.
45. `[?]` UE that predicts its own next pass from cached ephemeris and sleeps deterministically (zero-scan idle mode).

## C. Beam management, spot beams, and payload resource allocation

46. `[E]` Beam hopping: illuminate N of M beams per hop period; measure per-beam queue delay and fairness.
47. `[E]` Beam hopping pattern optimization under a demand map (population-weighted); compare greedy / ILP / RL.
48. `[E]` Beam layout comparison: hexagonal vs demand-adaptive vs one-beam-per-hot-city.
49. `[E]` Quasi-Earth-fixed beam steering: satellite steers to hold a cell, then hard-switches; measure the switch discontinuity.
50. `[R→E]` Beam edge vs beam center UE performance distribution over a full pass (CDF of SINR by radial position).
51. `[E]` Frequency reuse factor sweep (1, 3, 4, 7) with real ACI from adjacent beams.
52. `[E]` Inter-beam interference from *other satellites* of the same constellation (co-channel, different orbital plane).
53. `[E]` Inter-constellation interference: Starlink beam into a OneWeb UE terminal (real TLEs, real geometry).
54. `[E]` Beam nulling / spatial isolation toward a protected zone (radio astronomy quiet zone, military exclusion).
55. `[E]` Multi-beam precoding with statistical CSI only (long-RTT CSI is always stale) vs instantaneous CSI upper bound.
56. `[E]` CSI staleness study: how much throughput is lost per millisecond of CSI age at 7.5 km/s?
57. `[E]` Power allocation across beams under a total DC power constraint and per-beam EIRP mask.
58. `[E]` Beam shutdown for energy saving over ocean/night side; coverage-hole vs energy tradeoff.
59. `[?]` Beam "breathing" (widen beam at low traffic, narrow at high traffic) — is antenna reconfiguration latency prohibitive?
60. `[E]` Beam-to-gateway mapping when a satellite sees 2 gateways; feeder-link load balancing.
61. `[E]` Beam handover (intra-satellite, beam-to-beam) vs satellite handover: separate the two effects, which dominates interruption?
62. `[E]` Beam hopping + slicing interaction: does a URLLC slice survive a hopping duty cycle?
63. `[X]` ISAC-driven beam/band selection: sense rain cells, re-map cells to satellites and bands (mirrors the multi-band NTN ISAC paper).
64. `[?]` Random beam hopping as a privacy/anti-traffic-analysis mechanism.

## D. Mobility and handover (deep, since `ntn-cho` exists)

65. `[R]` Trigger comparison campaign: A3 / A4 / A5 / D1 / D2 / T1 / elevation / TA / SINR-predictive, one figure.
66. `[R]` TTT and HOM (hysteresis) grid search for delay minimization per mobility class.
67. `[R]` Ping-pong quantification and suppression (shipped result — extend to 3 constellations and 100 seeds).
68. `[E]` Conditional-handover candidate-set size sweep: 1 / 2 / 4 / 8 prepared cells vs signaling overhead vs success rate.
69. `[E]` CHO condition expiry: what happens when all prepared candidates go stale simultaneously (pass geometry change)?
70. `[E]` Handover interruption time decomposition: RACH + RRC + path switch + PDCP reordering, per orbit altitude.
71. `[E]` Make-before-break / DAPS handover over an NTN link; duplicate-detection cost.
72. `[E]` Group handover: 10 000 UEs in a beam hand over at once — signaling storm on the Xn/NG interface.
73. `[E]` Group handover with staggered timing (deliberate de-synchronization) vs simultaneous.
74. `[E]` Handover with regenerative payload (gNB on board): Xn over ISL vs NG over feeder — which path is faster?
75. `[E]` Feeder-link switchover (gateway handover) as a distinct event: soft vs hard, and its user-plane visibility.
76. `[E]` Service-link + feeder-link switch coinciding (worst-case double break).
77. `[E]` Handover during rain fade: two failure causes stacking.
78. `[E]` Handover across orbital planes (seam crossing in a Walker-Star constellation) — the "seam problem" made measurable.
79. `[E]` Polar-region handover storm: satellite density peaks near poles, dwell times shrink.
80. `[E]` LEO → GEO handover (vertical handover) for a session that must not drop.
81. `[E]` LEO → TN handover and back, with the TN cell being a small cell (asymmetric footprints).
82. `[E]` Handover of a high-speed platform: aircraft at 900 km/h against satellite at 27 000 km/h (relative geometry pathologies).
83. `[E]` Handover for a train in a valley with intermittent blockage + satellite motion.
84. `[R]` Predictive handover from the digital twin: `/predict/handover` in the loop, measure prediction horizon vs accuracy.
85. `[R]` RL handover agent (ns3-ai) vs TTE-aware heuristic vs A3 — sample-efficiency and generalization to unseen constellations.
86. `[E]` GAT/GNN-based handover prediction using the ISL graph as input (95.2 % shipped — test transfer to a different constellation).
87. `[?]` Handover decisions made *by the UE* (UE-autonomous mobility) with only ephemeris and no measurement reports.
88. `[E]` Measurement-report suppression: how few RSRP reports can you send and still make correct handover decisions?
89. `[E]` Handover failure and radio-link-failure recovery: T310/T311 tuning for NTN RTTs.
90. `[E]` Conditional handover under adversarial/spoofed measurement reports.
91. `[E]` Load-aware handover: pick the less-loaded satellite, not the strongest — throughput vs SINR tradeoff.
92. `[E]` Handover with QoS-flow-aware prioritization (URLLC UEs handed over first).
93. `[E]` Feeder-vs-user-link spectral coexistence handover (the Deep-Q paper's setup): choose the satellite that minimizes feeder interference.
94. `[E]` Effective-service-time maximization as the objective instead of handover count.
95. `[?]` Handover-free operation: hold one satellite until link death, accept the outage — is it ever better?
96. `[E]` Multi-connectivity instead of handover: soft handover via dual reception from two satellites.

## E. TN–NTN integration and multi-connectivity

97. `[R]` NR-DC with a terrestrial master and satellite secondary (mmwave DC patches already in tree); goodput and delay vs sat-only / TN-only.
98. `[E]` Split bearer with per-packet steering by predicted RTT; PDCP reordering buffer sizing.
99. `[E]` Uplink on TN, downlink on NTN (asymmetric split) for a coverage-edge UE.
100. `[E]` NTN as a backhaul for a rural TN cell (IAB-over-satellite), with real user traffic behind it.
101. `[E]` NTN backhaul + local breakout: which flows stay local?
102. `[E]` TN outage / disaster: TN cells die, satellite absorbs the load; measure the transition transient.
103. `[E]` Nomadic cell-on-wheels with satellite backhaul during a stadium event.
104. `[E]` Coverage continuity along a highway with sparse TN and continuous NTN.
105. `[E]` Handover hysteresis asymmetry between TN and NTN (sticky TN preference policy) — cost of stickiness.
106. `[E]` Cost-aware steering: satellite bytes are expensive, TN bytes are cheap; policy-driven ATSSS.
107. `[E]` ATSSS / MPTCP over TN+NTN with a scheduler that knows the orbit.
108. `[E]` Same-band TN+NTN with the satellite as an *interferer* to the TN uplink (aggregate uplink noise rise).
109. `[E]` Same-band TN+NTN with the TN as an interferer to satellite uplink reception (aggregate from millions of terminals).
110. `[?]` TN and NTN cooperating as a distributed MIMO array (joint transmission across 400 km baseline) — coherence is likely impossible; quantify why.

## F. Spectrum sharing, coexistence, and regulatory scenarios

111. `[E]` MSS-band sharing between two NGSO operators under an ITU EPFD mask; measure mask compliance in-sim.
112. `[E]` NGSO–GSO arc avoidance: LEO must stop transmitting near the GEO arc; capacity cost of the exclusion angle.
113. `[E]` Supplemental-coverage-from-space (SCS) in terrestrial MNO spectrum: out-of-country spillover / border leakage.
114. `[E]` Cross-border interference: satellite beam covers 3 countries with 3 different licensees.
115. `[E]` Dynamic spectrum access: satellite as a secondary user in TV whitespace / CBRS-like bands with a SAS.
116. `[E]` Radio-astronomy quiet-zone protection (e.g. SKA): beam avoidance schedule vs coverage loss.
117. `[E]` Passive-sensing band protection (23.6–24 GHz water vapour) — out-of-band emission budget.
118. `[E]` Feeder-link and user-link on the same band (full-frequency reuse) with self-interference cancellation.
119. `[E]` Aggregate interference from 10 constellations × 5000 satellites into one victim receiver (Monte Carlo over epochs).
120. `[?]` Spectrum "leasing" market between operators simulated as an auction inside the RIC.
121. `[E]` Coexistence with airborne radar / radio altimeter in adjacent band during aeronautical NTN service.
122. `[E]` Coexistence during ISL laser vs RF fallback (band pressure relief).

## G. Capacity, scheduling, MAC

123. `[R]` Access-link congestion: 100 → 100 000 UEs in one beam, throughput/delay/fairness collapse curve.
124. `[E]` Scheduler comparison under 25 ms RTT: RR / PF / max-C-I / delay-aware / EDF; HARQ feedback lag included.
125. `[E]` HARQ disabled vs enabled in NTN (Rel-17 allows disabling): BLER target and RLC ARQ compensation.
126. `[E]` Number of HARQ processes needed to fill a 540 ms GEO RTT; memory cost on the UE.
127. `[E]` RLC AM vs UM over long RTT; poll timers and status-report overhead.
128. `[E]` PDCP discard timer vs orbital delay variation (packets discarded because the orbit moved).
129. `[E]` Link adaptation with 25 ms stale CQI: outer-loop link adaptation gain.
130. `[E]` MCS selection with predicted (ephemeris-derived) SINR instead of reported CQI.
131. `[E]` Grant-free / configured-grant uplink for periodic IoT to avoid the RTT penalty.
132. `[E]` Semi-persistent scheduling aligned to the pass geometry.
133. `[E]` Uplink timing advance drift within a long grant (drift compensation inside the transmission).
134. `[?]` Scheduling with a *negative* delay budget: schedule now for where the satellite will be.
135. `[E]` Buffer sizing on the satellite payload: bufferbloat in space; AQM (CoDel/FQ-CoDel) on board.
136. `[E]` Per-beam admission control with a hard EIRP/power cap.
137. `[E]` Overbooking analysis: how much can a beam oversubscribe before p99 breaks?
138. `[E]` Diurnal load following: beam capacity vs the demand wave moving with the sun.

## H. IoT, mMTC, discontinuous coverage, store-and-forward

139. `[E]` NB-IoT-NTN with a single satellite and 90-minute revisit: end-to-end report latency distribution.
140. `[E]` Store-and-forward payload (Rel-19+ direction): satellite buffers uplink, downlinks at the next gateway pass.
141. `[E]` Discontinuous-coverage assistance information: UE told when to wake; energy saved vs signaling.
142. `[E]` 1 000 000 sensors, 1 satellite, 1 pass: how many reports get through?
143. `[E]` Agricultural sensor field with a daily report budget and a solar-charged battery.
144. `[E]` Wildlife/asset tracking with mobility + intermittent coverage + tiny payloads.
145. `[E]` Maritime AIS-like reporting via NTN with vessel density hotspots.
146. `[E]` Pipeline/grid telemetry with hard latency SLA vs revisit gap — provable infeasibility regions.
147. `[E]` Energy-aware RL scheduler for NTN-IoT devices (mirrors the 6G-NTN-IoT RL paper).
148. `[?]` Opportunistic device-to-device relay so one IoT node with a pass uplinks for its neighbours.
149. `[E]` DTN / bundle protocol over an intermittently connected LEO chain.
150. `[E]` Emergency SOS messaging: 1 message, worst-case elevation, measure success probability and time-to-delivery.

## I. Routing, ISLs, and mega-constellation topology

151. `[R→E]` Multi-layer routing (LEO+MEO+GEO) with ISLs, real TLEs, and traffic matrices.
152. `[E]` +Grid ISL topology vs random ISL topology vs no ISL (bent-pipe only) — path length and stretch.
153. `[E]` Seam-crossing ISLs in Walker-Star (counter-rotating planes): allow or forbid, measure the cost.
154. `[E]` Link-state routing churn: how often does the shortest path change, and can OSPF-like protocols keep up?
155. `[E]` Geographic / greedy forwarding vs Dijkstra vs contact-graph routing.
156. `[E]` Precomputed snapshot routing (Hypatia-style): snapshot interval vs suboptimality.
157. `[E]` Path-reordering problem: out-of-order delivery when routes flip mid-flow (a known LEO pathology).
158. `[E]` Multipath routing / traffic splitting across ISL paths with correlated RTTs.
159. `[E]` Congestion hotspots over transoceanic paths (the "great circle funnel").
160. `[E]` ISL failure resilience: kill 1/5/10 % of ISLs randomly and by targeted attack.
161. `[E]` Satellite failure resilience: a whole plane goes dark (launch failure / solar event).
162. `[E]` Ground-station-limited routing: only 20 gateways worldwide, all traffic funnels through them.
163. `[E]` Laser ISL acquisition/tracking time as a routing constraint (link setup cost of seconds).
164. `[E]` ISL capacity asymmetry (intra-plane 100 Gb/s optical, inter-plane 10 Gb/s) shaping the topology.
165. `[?]` Routing with a "time-expanded graph" including future topology (route into the future).
166. `[E]` Segment routing / SRv6 over a satellite mesh, with the path encoded at ingress.
167. `[E]` In-network caching on satellites (CDN in orbit): hit rate vs storage vs orbit period.
168. `[E]` Multicast/broadcast over a moving mesh (software update push to 1 M UEs).
169. `[?]` BGP-in-space: each orbital plane as an AS; convergence disaster study.
170. `[E]` Anycast to the nearest gateway with the "nearest" changing every 90 s.
171. `[E]` Network-coded ISL relaying to hide link flaps from the transport layer.
172. `[E]` Traffic engineering with a centralized SDN controller on the ground vs distributed on board.
173. `[E]` Controller placement problem: where do you put the SDN controller for a 5000-satellite mesh?

## J. Transport and application layer

174. `[E]` TCP CUBIC vs BBRv3 vs Reno over a LEO path with handover-induced RTT jumps.
175. `[E]` Non-congestive loss misinterpretation: fading loss read as congestion; quantify throughput loss.
176. `[E]` RTT-jump-triggered spurious retransmission after handover.
177. `[E]` QUIC vs TCP over LEO, including connection migration across handovers.
178. `[E]` HTTP/3 page-load time over LEO vs GEO vs TN (web QoE).
179. `[E]` DASH/HLS adaptive video over LEO with periodic 15-second handover glitches; rebuffering rate.
180. `[E]` Low-latency live streaming (LL-HLS/WebRTC) over LEO; the "robust live streaming" problem.
181. `[E]` Cloud gaming over LEO: input-to-photon latency budget with handover spikes.
182. `[E]` VoIP/VoNR MOS over a full pass with mid-call handovers.
183. `[E]` Video conferencing with jitter-buffer adaptation keyed to predicted handover times.
184. `[E]` Dynamic pacing keyed to predicted handover activity (the "dynamic pacing" paper) — reproduce and extend.
185. `[E]` AQM on the gateway vs on the satellite vs on the UE: where should the queue live?
186. `[E]` TLS/QUIC handshake cost over 540 ms GEO RTT; 0-RTT resumption benefit.
187. `[E]` DNS resolution latency over NTN and the case for on-satellite resolvers.
188. `[E]` Performance-enhancing proxy (PEP) / TCP splitting over a satellite link and its conflict with E2E encryption.
189. `[E]` Federated-learning round time over LEO with stragglers caused by pass geometry.
190. `[E]` Model/checkpoint upload from an edge site via NTN (huge elephant flows) vs interactive traffic (fairness).
191. `[?]` LLM inference request/response over NTN: token-streaming QoE model.
192. `[E]` Multipath QUIC across two satellites of different constellations.
193. `[E]` Application-layer FEC (RaptorQ) vs ARQ vs HARQ layering over NTN — where is the best place to add redundancy?

## K. RAN architecture, core network, regenerative payloads, edge

194. `[R]` Transparent vs regenerative (RU / RU+DU / full gNB) payload A/B on measured OWD (shipped — extend to 5 orbits and 3 traffic classes).
195. `[R]` Functional-split feasibility (Option 2 / 7.2a / 7.2b / 8) vs feeder-link capacity and latency.
196. `[E]` Split-8 fronthaul over a feeder link: bandwidth explosion, hard infeasibility proof.
197. `[E]` DU on satellite, CU on ground, F1 over feeder with orbital delay variation; F1 timer tuning.
198. `[E]` gNB-on-board with the core on the ground: NG interface over a moving link, NGAP timers.
199. `[E]` Full 5GC on board (AMF+SMF+UPF in orbit): registration and session setup entirely in space.
200. `[E]` UPF placement study: ground / gateway / satellite / ISL-mesh; per-flow path stretch.
201. `[E]` Multi-operator core sharing over one satellite RAN (RAN sharing / MOCN in space).
202. `[E]` Role switching: satellite converts from RU to full gNB when the feeder link dies (shipped as emergency scenario — extend to graceful/ungraceful transitions).
203. `[E]` MEC on satellite: offload decision (compute locally vs send to ground) with energy and latency cost.
204. `[E]` Orbital edge computing for Earth observation: process on board, downlink only inferences; bandwidth saved.
205. `[E]` Compute-vs-communication tradeoff curve for on-board AI (thermal and power constrained).
206. `[X]` Satellite as a serverless compute tier with cold-start penalties tied to visibility windows.
207. `[E]` Session/service continuity across UPF relocation caused by satellite movement.
208. `[E]` IMS/emergency-call anchoring when the serving gNB changes every 3 minutes.
209. `[E]` Network-function migration in orbit (live migrate a UPF across satellites).
210. `[?]` Consensus (Raft/Paxos) among satellites for distributed control state — quorum under 10 ms ISL delays and partitions.
211. `[E]` NWDAF-in-space collecting analytics with delayed data; staleness impact on decisions.
212. `[E]` FAPI-level study (`ntn-fapi`): L1↔L2 message timing budget when L1 is in orbit and L2 is on the ground.

## L. O-RAN, RIC, and AI-native control

213. `[R]` RIC placement A/B: on-board RT-RIC vs gateway vs cloud Near-RT (shipped — extend to a 3-tier hierarchy with conflicting policies).
214. `[R]` E2 latency from live slant geometry: does the <10 ms Near-RT budget ever hold for a ground RIC?
215. `[E]` xApp conflict scenario: mobility xApp vs energy-saving xApp vs slicing xApp fighting over the same beam.
216. `[E]` A1 policy update propagation delay to an on-board rApp/xApp.
217. `[E]` E2 indication flood: KPM reporting period vs feeder-link overhead (control-plane tax).
218. `[E]` xApp failover when the serving RIC satellite goes over the horizon.
219. `[E]` Federated xApp learning across satellites (each satellite trains locally, model aggregated at SMO).
220. `[E]` ONNX inference on board with a hard per-inference CPU budget; accuracy vs model size vs deadline.
221. `[E]` rApp-driven constellation-scale optimization (non-RT loop over hours) vs xApp (per-second loop).
222. `[E]` RIC-driven energy saving: shut beams/satellites, measure the KPI cost.
223. `[?]` "Digital-twin-in-the-loop" RIC: the RIC queries the twin for a 60-second lookahead before every decision.
224. `[E]` Adversarial xApp / compromised xApp injecting bad control actions; conflict-manager as a defense.
225. `[E]` SMO orchestration across space + ground + terrestrial O-RAN (cross-domain).
226. `[R]` FlexRIC real-wire vs stub equivalence check under load (bit-identical decisions — extend to 3 xApps and packet loss).
227. `[E]` Intent-based management: "keep URLLC p99 under 50 ms" expressed as intent, decomposed into policies.

## M. Slicing and QoS

228. `[R]` 3-slice (eMBB/URLLC/mMTC) LEO+GEO with URLLC mode-skip (shipped — extend to 6 slices and inter-slice preemption).
229. `[E]` Slice isolation breach: one slice bursts, measure the leakage into another's p99.
230. `[E]` Slice SLA under handover: does a slice's SLA survive a satellite change?
231. `[E]` V2X slice on a moving platform with a moving cell (double mobility).
232. `[E]` Emergency slice (SST=5) preemption during a disaster (shipped — extend to multi-agency priority levels).
233. `[E]` Per-slice admission control across a whole constellation, not per cell.
234. `[E]` Slice-aware routing over ISLs (URLLC gets the short path, eMBB gets the long one).
235. `[E]` Network slicing across two operators' satellites for one enterprise customer.
236. `[?]` "Slice follows the sun" — capacity reallocated by time zone.
237. `[E]` 5QI-to-satellite mapping: which orbit serves which 5QI best (a decision table produced by simulation).
238. `[E]` QoS flow remapping when the serving orbit changes LEO→GEO mid-session.

## N. Multi-orbit and SAGIN hierarchy

239. `[R]` Ground → UAV → HAPS → LEO → MEO → GEO 6-layer routing with per-layer latency bands.
240. `[E]` Orbit selection policy: latency-optimal vs capacity-optimal vs cost-optimal, per traffic class.
241. `[E]` MEO as an aggregation tier between LEO and GEO (rarely studied — worth a look).
242. `[E]` GEO as the control plane, LEO as the data plane (slow-broad + fast-narrow split).
243. `[E]` HAPS as a persistent local RIC/edge for a metro area, with LEO backhaul.
244. `[E]` UAV swarm as a moving relay mesh under a LEO umbrella.
245. `[E]` Vertical handover ladder: UE climbs LEO→MEO→GEO as elevation degrades.
246. `[E]` Multi-orbit diversity: same packet on LEO and GEO, first-arrival wins; duplication cost.
247. `[E]` Multi-orbit sensing fusion: GEO wide-area detection cues LEO high-res follow-up.
248. `[E]` Hierarchical decision: GEO does 10-minute planning, LEO does 1-second reaction, UE does 10-ms reaction.
249. `[E]` Cross-orbit ISL (LEO↔MEO↔GEO optical) as a backbone with huge slant ranges.
250. `[?]` Cislunar / lunar relay extension: Earth–Moon link with 1.3 s one-way delay as an extreme test of the same code paths.
251. `[?]` Mars-style DTN scenario purely as a stress test of the protocol timers.

## O. Energy, thermal, and platform constraints

252. `[E]` Satellite power budget over an orbit: eclipse periods force transmit-power reduction; coverage dips.
253. `[E]` Battery depth-of-discharge constraint limiting beam count on the night side.
254. `[E]` Thermal throttling of the on-board processor limiting regenerative-payload duty cycle.
255. `[E]` Solar-panel pointing vs antenna pointing conflict (attitude contention).
256. `[E]` Energy-per-delivered-bit metric across payload architectures (transparent vs regenerative).
257. `[E]` UE energy: handheld NTN battery drain per minute of satellite connection vs TN.
258. `[E]` IoT device energy per successful report vs revisit interval and RACH strategy.
259. `[E]` Constellation-scale energy accounting (Watt-hours per Terabyte delivered) — sustainability metric.
260. `[?]` Carbon-aware routing: prefer paths through satellites currently in sunlight.
261. `[E]` Radiation-induced bit errors / SEU on the on-board processor as a reliability model.
262. `[E]` Payload aging: EIRP degradation over 5 years and its effect on the link budget.

## P. Positioning, timing, sensing, ISAC

263. `[E]` LEO-based positioning (signals of opportunity) accuracy vs number of visible satellites.
264. `[E]` Hybrid TN+LEO positioning under user mobility (the Chalmers thesis setup).
265. `[E]` Clock synchronization over NTN: holdover accuracy when GNSS is denied.
266. `[E]` NTN-assisted time transfer to a terrestrial network (PTP over satellite).
267. `[E]` TDOA/FDOA-based UE geolocation from a single satellite over multiple epochs (regulatory location requirement).
268. `[E]` UE location report accuracy (TS 38.331) vs TA accuracy vs handover decision quality — a chain-of-errors study.
269. `[E]` ISAC: use the communication waveform to detect rain cells / sea state / aircraft.
270. `[E]` ISAC CRB (Cramér-Rao bound) tracking over a pass at Ka and 300 GHz (partly in `thz-ntn`).
271. `[E]` Sensing-communication resource split: how many symbols do you sacrifice for sensing?
272. `[E]` Satellite-based SAR/EO tasking triggered by a communication-plane anomaly.
273. `[?]` Using constellation Doppler measurements to infer ionospheric TEC maps as a byproduct.
274. `[E]` Emergency-caller localization accuracy requirement (e.g. 50 m) via NTN only — is it achievable?

## Q. Security, resilience, adversarial

275. `[E]` GNSS-denied UE: no position, no TA prediction; degrade-gracefully study.
276. `[E]` GNSS spoofing → wrong TA → uplink interference to neighbouring beams (an attack with a PHY blast radius).
277. `[E]` Uplink jammer inside a beam footprint: how many UEs lose service, and can the RIC detect it?
278. `[E]` Smart jammer that follows the beam-hopping pattern.
279. `[E]` Downlink spoofing: fake SSB/SIB19 from a ground transmitter (fake satellite cell).
280. `[E]` Replay attack on RRC signaling over a long-RTT link.
281. `[E]` DDoS on the RACH resource of a satellite cell (signaling-plane flood).
282. `[E]` Compromised satellite acting as a routing black hole / sinkhole in the ISL mesh.
283. `[E]` Traffic-analysis resistance: can an eavesdropper on the downlink infer beam load and user locations?
284. `[E]` Lawful-interception / regulatory-compliance data path when the UPF is in orbit and crosses jurisdictions.
285. `[E]` Key management for 5000 satellites with intermittent connectivity.
286. `[X]` Satellite QKD interleaved with the comms link (spare capacity cost).
287. `[E]` Post-quantum handshake sizes over a constrained NTN link (kilobyte certificates on a 1 kb/s IoT uplink).
288. `[E]` Jamming-resilient handover: hand over *away* from a jammed satellite as a defense.
289. `[?]` Deliberate constellation-level deception (moving beams to mask a ground activity).
290. `[E]` Insider threat at the gateway; blast radius of one compromised gateway.
291. `[E]` Cascading failure: gateway loss → routing reconvergence → congestion collapse → mass handover.

## R. THz, optical, and novel PHY

292. `[R]` 100 GHz – 1 THz atmospheric window mapping vs elevation (shipped — extend to a global humidity map, not one profile).
293. `[E]` THz ISL (no atmosphere) vs THz downlink (crippling attenuation) — the honest capability boundary.
294. `[E]` UM-MIMO 128×128 beam-tracking over a LEO pass with EKF (shipped — extend to hybrid beamforming and codebook quantization).
295. `[E]` RIS on a building facade extending a THz satellite beam into a shadowed street.
296. `[E]` RIS on a HAPS as a passive relay for a LEO beam.
297. `[E]` Optical (FSO) feeder link with cloud-blockage statistics and site diversity (2/3/5 gateway sites).
298. `[E]` FSO uplink turbulence (Cn²) and adaptive optics gain.
299. `[E]` Hybrid RF/FSO feeder with make-before-break switching on cloud prediction.
300. `[?]` Beam-squint / true-time-delay requirement for a wideband THz array at LEO angular rates.
301. `[?]` Orbital-angular-momentum multiplexing over a satellite link (probably a dead end — quantify why).
302. `[?]` Cell-free / distributed MIMO across a satellite cluster (formation flying) with phase sync over ISL.
303. `[E]` Sub-THz ISAC combining communication and debris detection.

## S. Verticals: vehicular, maritime, aeronautical, special

304. `[R]` Rural-highway V2X with LEO direct + relay (shipped — extend to tunnel/overpass blockage traces).
305. `[E]` Platooning with safety messages over NTN: is the 100 ms budget ever met?
306. `[E]` Cooperative-perception (raw sensor sharing) over NTN — bandwidth reality check.
307. `[E]` Teleoperated driving over NTN with the actual control loop simulated.
308. `[E]` Maritime: container ship with a stabilized VSAT in high sea state (pointing loss time series).
309. `[E]` Maritime mesh: ships relaying for ships (ISL-analogue on the ocean).
310. `[E]` Fishing fleet IoT with 1000 vessels sharing one beam.
311. `[E]` Aeronautical: transoceanic flight with continuous coverage and 900 km/h Doppler contribution.
312. `[E]` Aircraft cabin: 300 passengers behind one satellite terminal (aggregation + fairness).
313. `[E]` Drone-corridor BVLOS command-and-control over NTN with a reliability SLA.
314. `[E]` Urban air mobility with dense low-altitude traffic and a satellite fallback link.
315. `[E]` Rail: high-speed train with a roof array crossing satellite beams and tunnels.
316. `[E]` Mining/energy remote site with a private 5G island and NTN backhaul.
317. `[E]` Disaster response: ad-hoc TN restored via NTN backhaul, priority traffic, multi-agency slices.
318. `[E]` Public-safety push-to-talk group call over NTN with 200 participants.
319. `[E]` Polar research station: extreme latitude, low elevation, GEO invisible, LEO only.
320. `[E]` Mountain search-and-rescue with handheld direct-to-satellite SOS.
321. `[E]` Refugee-camp connectivity at extreme oversubscription; fairness policy design.
322. `[E]` Precision agriculture with RTK corrections delivered via NTN (latency-sensitive small messages).
323. `[?]` Space-to-space service: NTN serving other satellites (CubeSat as a UE).
324. `[?]` High-altitude balloon fleet as a moving mesh with stratospheric winds as the mobility model.

## T. Orbital dynamics, space environment, failures

325. `[E]` TLE staleness study: propagate from a 1/3/7/14-day-old TLE, measure position error and its network-layer consequence.
326. `[E]` SGP4 vs high-fidelity numerical propagation divergence over 24 h and its effect on handover decisions.
327. `[E]` J2 drift and constellation phasing degradation over months (walk-away from the design geometry).
328. `[E]` Station-keeping maneuver: a satellite thrusts, drops out of service for 10 minutes.
329. `[E]` Collision-avoidance maneuver cascade: 20 satellites maneuver in one hour, network re-plans.
330. `[E]` Space-weather event: increased drag lowers the whole constellation, geometry and Doppler shift.
331. `[E]` Solar radio burst as a wideband noise event on the uplink.
332. `[E]` Single-satellite failure vs plane failure vs random 5 % failure — comparative resilience.
333. `[E]` Launch/deployment ramp: constellation at 20 %, 50 %, 100 % completeness (coverage vs completeness curve).
334. `[E]` End-of-life deorbit: capacity decay as satellites retire faster than replacements launch.
335. `[?]` Kessler-lite scenario: debris event removes a shell; graceful degradation of the network service.
336. `[E]` Eclipse-season effects combined with the power scenarios in Section O.
337. `[E]` Orbit-raising phase: satellite serves traffic at 350 km before reaching 550 km (different link budget).
338. `[E]` Argument-of-latitude-dependent load: satellites over the ocean idle, over land saturated — utilization histogram.

## U. Economics, operations, multi-tenancy

339. `[E]` Cost-per-bit by orbit and payload architecture, fed by the simulated traffic volume.
340. `[E]` Multi-MNO shared LEO cell with a measured cost split (shipped — extend to 4 MNOs and unequal demand).
341. `[E]` Capacity-market simulation: operators bid for beam-hours.
342. `[E]` SLA-violation penalty accounting over a month of simulated operation.
343. `[E]` Techno-economic sweep: subscriber density vs required constellation size vs ARPU break-even.
344. `[E]` Gateway siting optimization (where to build 20 gateways) under weather and politics constraints.
345. `[E]` Roaming between constellations: which operator serves you where, and the handover between them.
346. `[?]` "NTN neutral host" model where the spacecraft is spectrum-agnostic and rents itself out per pass.
347. `[E]` Regulatory-driven service denial by geography (geofencing) and its handover implications.

## V. Methodology, benchmarking, and tooling scenarios (meta)

348. `[R]` Cross-simulator validation: same scenario in ns3-ntn-toolkit vs Hypatia vs StarPerf vs 5G-LENA-NTN; publish the delta.
349. `[R]` Scalability benchmark: wallclock and RAM vs number of satellites/UEs; find the practical ceiling.
350. `[E]` Distributed/parallel simulation (MPI) partitioned by orbital plane.
351. `[E]` Statistical-confidence study: how many seeds do you actually need for a handover-count claim?
352. `[E]` Sensitivity analysis / Sobol indices over the 30 most important NTN parameters.
353. `[E]` Reproducibility harness: pinned TLE epoch + seeds + hashes, re-run 6 months later, prove bit-equality.
354. `[E]` Abstraction-fidelity ladder: same question answered with (a) closed-form, (b) system-level ns-3, (c) Sionna RT — where does the answer change?
355. `[E]` Digital-twin-vs-simulation consistency: does the FastAPI predictor agree with the ns-3 ground truth?
356. `[E]` Trace-driven realism: replay real Starlink RTT/throughput measurement traces and check the simulator reproduces them.
357. `[E]` Calibration campaign against all TR 38.821 reference scenarios, published as a conformance table.
358. `[E]` Regression gate: every example's KPIs bounded by physics-derived assertions (extend `check_ntn_standards.py`).
359. `[?]` Automated scenario generation: an LLM proposes parameter sets, the simulator scores them, interesting regions get explored.
360. `[E]` RL-environment zoo: package 10 of the scenarios above as Gymnasium envs with fixed baselines and a leaderboard.
361. `[E]` Curriculum learning across orbits: train an agent on GEO, transfer to LEO.
362. `[E]` Sim-to-real gap study using a hardware-in-the-loop channel emulator (needs lab kit).
363. `[E]` Determinism audit: does enabling the RIC/AI bridge break reproducibility?
364. `[?]` Energy/time cost of the simulation itself as a first-class metric (green simulation).

## W. Wild, speculative, probably-bad ideas (kept deliberately)

365. `[?]` Simulate the *entire* Starlink Gen2 (30 000 satellites) with per-UE PHY — almost certainly infeasible; find out where it dies.
366. `[?]` Treat the constellation as a distributed supercomputer and simulate an all-reduce across it.
367. `[?]` Blockchain-based inter-operator spectrum settlement over ISLs.
368. `[?]` Satellites bidding against each other in an auction to serve each UE (market-based scheduling).
369. `[?]` Swarm/ant-colony routing over the ISL mesh (probably worse than Dijkstra — measure by how much).
370. `[?]` Biologically inspired "immune system" for detecting compromised satellites.
371. `[?]` Semantic communication over NTN: send meaning, not bits; measure task accuracy per bit.
372. `[?]` Generative channel model (diffusion model trained on Sionna output) as a fast surrogate PHY.
373. `[?]` Digital-twin-driven predictive pre-fetch: satellite caches content for a city before it flies over.
374. `[?]` UE that intentionally lies about its measurements to get better service (game-theoretic misreporting).
375. `[?]` Zero-signaling handover using only a globally shared deterministic schedule (no measurements, no RRC).
376. `[?]` Constellation as a giant phased array for radio astronomy while also serving traffic.
377. `[?]` "Latency arbitrage" scenario: financial trading over LEO vs fibre great-circle comparison.
378. `[?]` NTN for space-based solar-power telemetry (an excuse to model very high power platforms).
379. `[?]` Simulating an NTN outage the way a chaos-engineering tool would (random fault injection at every layer).
380. `[?]` Time-reversed simulation (run the pass backwards) purely as a correctness check on the models.
381. `[?]` Ultra-long simulation: 30 simulated days of one cell, to catch slow drifts nobody sees in 600 s runs.
382. `[?]` One-UE-per-satellite extreme: 5000 satellites each serving exactly one UE (pathological scheduling regime).
383. `[?]` Deliberately wrong physics as a control experiment (flat Earth, no Doppler) to show how much each effect matters.

## X. Campaign-level bundles (how to package the above into papers/demos)

384. "Handover taxonomy paper": D.65–D.96 as a single 9-trigger × 7-mobility-class × 3-orbit matrix.
385. "Payload architecture decision guide": K.194–K.202 + O.252–O.256 producing a table an operator could actually use.
386. "Transport over LEO reality check": J.174–J.185 with real handover traces from `ntn-cho`.
387. "NTN-IoT feasibility envelope": H.139–H.150 producing a (revisit interval × device density × latency SLA) feasibility surface.
388. "Coexistence casebook": F.111–F.122 with EPFD masks as pass/fail gates.
389. "Resilience under attack and failure": Q.275–Q.291 + T.325–T.338 as one chaos campaign.
390. "AI-native control benchmark": L.213–L.227 + V.360–V.363 as a public RL leaderboard.
391. "Multi-orbit orchestration": N.239–N.251 with a single latency/capacity/cost Pareto front.
392. "Calibration and cross-simulator credibility": V.348–V.358 as the toolkit's credibility paper.
393. "THz/optical capability boundary": R.292–R.303, honest about what does not work.
394. "Verticals volume": S.304–S.324, one section per vertical, all from the same code base.

## Y. Loose fragments not yet placed

395. Interruption-time budget as a hard SLA: which scenarios can guarantee <20 ms?
396. What is the *minimum* signaling to keep a session alive across a 5-satellite pass chain?
397. Is there a closed-form for expected handover count per hour given (altitude, inclination, latitude, beam width)? Validate numerically.
398. Distribution (not mean) of dwell time per satellite per latitude band.
399. Correlation between consecutive handover intervals (is it renewal-like or bursty?).
400. Beam-load autocorrelation as an input to predictive scheduling.
401. "Coverage number" statistics: how many satellites above 25° elevation as a function of latitude and constellation.
402. The effect of UE clustering (cities) vs uniform placement on every conclusion above — a systematic re-run.
403. Terrain masking (real DEM) as a first-class blocker for low-elevation links.
404. Building-height-aware urban satellite visibility (raytraced sky-view factor).
405. Foliage seasonality (summer vs winter tree attenuation) for rural direct-to-device.
406. Indoor penetration for direct-to-device — probably hopeless, quantify the dB gap.
407. Body-blockage model for a handheld pointed at the sky vs held at the ear.
408. UE mobility inside a beam vs beam mobility over the UE: separate the two Dopplers cleanly.
409. Time-of-day and day-of-week traffic seeds derived from real MNO curves.
410. Multi-day simulation with realistic weather time series driving all fade models simultaneously.
411. Joint optimization scenario: beam hopping + handover + slicing + routing all decided by one agent (does it beat four separate agents?).
412. Ablation of the toolkit itself: which module, when removed, changes each headline number?
