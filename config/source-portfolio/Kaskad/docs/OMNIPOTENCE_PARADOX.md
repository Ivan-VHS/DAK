# The Stone Paradox and the Logic of Omnipotence

**Research identifier:** KASKAD-OMNI-001  
**Model version:** kaskad.omnipotence-paradox.v1  
**Document type:** philosophical analysis and executable consistency model  
**Status:** application model; not a theorem, proof-assistant result, or theological verdict  
**Canonical implementation:** [Reaper rule module](../research/omnipotence_paradox.rpr)  
**Regression checks:** [Reaper tests](../tests/omnipotence_paradox_tests.rpr)

## 1. The question

Can an omnipotent agent create a stone so heavy that the same agent cannot lift it?

The familiar two-horn argument is:

1. If the agent cannot create the stone, there is an action it cannot perform.
2. If the agent can create the stone, there is an action it cannot perform afterward: lifting that stone.
3. Therefore, the agent is not omnipotent.

The apparent force depends on what "omnipotent" means, what counts as a possible task, and whether the agent's power is essential or can change over time. Those assumptions must be explicit before the conclusion follows.

## 2. Historical and source note

There is no secure basis here for naming one person as the inventor of the exact popular wording. Thomas Aquinas is important because *Summa Theologiae*, First Part, Question 25, Article 3 gives the classical account: omnipotence concerns what is absolutely possible; a description that entails a contradiction does not describe a possible object of power. Aquinas is therefore a major source for a response to the problem, not a securely established author of its familiar modern wording.

The earlier conversational association with Augustine and al-Ghazali should not be read as an attribution of the stone paradox to either author. Al-Ghazali's argument about two allegedly omnipotent beings with conflicting wills is a different argument about divine uniqueness. No source in this study establishes Augustine as the author of the stone formulation.

## 3. Make the hidden assumptions explicit

Let:

- \(a\) be the agent;
- \(s\) be the proposed stone;
- \(t_0\) be the time before creation;
- \(t_1\) be the time after creation;
- \(O(a,t)\) mean that \(a\) is omnipotent at time \(t\);
- \(C(a,s,t_0)\) mean that \(a\) can create \(s\) at \(t_0\);
- \(L(a,s,t_1)\) mean that \(a\) can lift \(s\) at \(t_1\).

The challenge is not merely whether a very heavy stone can exist. It asks for a stone whose defining property is relational: after its creation by \(a\), \(a\) cannot lift it.

The profile of omnipotence has at least four independent choices:

| Dimension | Option A | Option B |
|---|---|---|
| Scope | All logically possible tasks | Any description, including contradictions |
| Temporal persistence | Essential / necessary | Contingent / may be lost |
| Logic | Classical | Explicitly nonclassical |
| Self-limitation | Not admitted by the profile | Admitted by the profile |

The software model records these choices rather than silently choosing one.

## 4. The classical logical-possibility response

On the classical profile used by Aquinas, "all things" means all things that are absolutely possible. If a proposed task entails both a property and its negation under the same conditions, it does not identify a possible task.

Applied to essential omnipotence:

- If the agent is essentially omnipotent, its being unable to lift some stone is incompatible with the declared profile.
- The description "a stone that this essentially omnipotent agent cannot lift" is excluded under that profile.
- The exclusion is not treated as a failure of lifting strength; the requested description fails the profile's possibility condition.

This is a conditional analysis of a definition. It does not prove that any particular being exists.

## 5. Why the debate does not end with "contradictions are impossible"

The philosophical literature raises more careful versions of the challenge.

**Action versus result.** A definition may quantify over actions an agent can perform, or over states of affairs the agent can bring about. These are not automatically the same. A task may be possible for some agent in some circumstances while being unavailable to an agent under the very conditions specified in the task.

**Essential versus contingent omnipotence.** If omnipotence is contingent, an agent might perform an action that changes or relinquishes its later capacities. That scenario does not describe an essentially omnipotent agent remaining omnipotent at every time. It changes the premise being tested.

**Conditional versus actual inability.** From "if the agent creates the stone, it will be unable to lift it" one cannot infer, without an additional temporal premise, "the agent is already unable to lift it." The executable model keeps the conditional future result separate from a present limitation.

**Unrestricted descriptions.** Saying that an agent can perform literally every description, including contradictions, requires more than ordinary classical logic. Kaskad marks this as under-specified rather than pretending the classical rule engine has resolved it.

The model therefore does not declare one philosophical school victorious. It reports which premise set is internally aligned, conflicting, or incomplete.

## 6. Executable model

The Reaper module accepts a four-part profile and three separate task/capability facts:

~~~text
[power_scope, temporal_persistence, logic_profile, self_limitation]
[task_is_logically_possible, can_create_candidate, can_lift_candidate]
~~~

Example profiles:

~~~text
["logically-possible", "essential", "classical", false]
["logically-possible", "contingent", "classical", true]
["unrestricted-descriptions", "essential", "classical", false]
["logically-possible", "essential", "nonclassical", false]
~~~

The first vector declares the philosophical profile. The second keeps task coherence, creation, and later lifting as separate inputs. The result is a decision label, not a truth value for the existence of God and not a formal proof. Relevant outcomes include:

| Output | Meaning |
|---|---|
| problematic-stone-excluded-as-impossible-task | The task is excluded because the selected classical profile marks it logically impossible. |
| contradicts-essential-omnipotence-premise | The agent creates the candidate but cannot lift it, conflicting with essential omnipotence. |
| essential-capacity-failure-at-creation | A declared possible task cannot be created despite essential omnipotence. |
| candidate-does-not-satisfy-unliftable-description | The created candidate can be lifted, so it does not meet the paradox's description. |
| contingent-omnipotence-ends-after-creation | A contingent agent loses the relevant later capacity after the action. |
| capacity-loss-not-explained-by-profile | Later inability is supplied without an admitted self-limitation premise. |
| conditional-future-limitation-only | A future conditional does not by itself establish a current limitation. |
| requires-explicit-nonclassical-semantics | A nonclassical profile needs its own declared semantics. |
| unrestricted-task-domain-underdefined | "Every description" is not a sufficiently specified classical task domain. |

Run the checks with the repository's pinned Reaper runtime:

~~~sh
python -m reaper --check research/omnipotence_paradox.rpr
python -m reaper --check tests/omnipotence_paradox_tests.rpr
python -m reaper tests/omnipotence_paradox_tests.rpr
~~~

The CI workflow is configured to run these commands when either file changes. A passing test confirms the implementation's declared cases only; it does not prove a philosophical thesis.

## 7. Scope and non-claims

This first vertical slice:

- formalizes the four profile dimensions and temporal inference gap;
- rejects malformed inputs;
- covers essential, contingent, unrestricted, and nonclassical profiles;
- keeps model evidence separate from formal proof;
- leaves K3 axioms, claim registry entries, and theorem statuses unchanged.

It does not implement a complete modal logic, solve every variant of the omnipotence paradox, decide between theological traditions, or claim that the philosophical literature has been exhaustively reviewed.

## 8. References

1. Thomas Aquinas, *Summa Theologiae*, I, q. 25, a. 3, "Whether God is omnipotent?" Primary text and English translation: [New Advent](https://www.newadvent.org/summa/1025.htm).
2. "Omnipotence," *Internet Encyclopedia of Philosophy*, section "The Self-Consistency of Omnipotence": [iep.utm.edu/omnipote](https://iep.utm.edu/omnipote/). Discusses the stone paradox, the logical-possibility response, and action/result accounts.
3. "Omnipotence," *Stanford Encyclopedia of Philosophy*, revised 21 May 2026: [plato.stanford.edu/entries/omnipotence](https://plato.stanford.edu/entries/omnipotence/). Discusses the scope of omnipotence and essential/contingent analyses.
4. Harry G. Frankfurt, "The Logic of Omnipotence," in *Necessity, Volition, and Love*, Cambridge University Press. [Chapter record](https://www.cambridge.org/core/books/abs/necessity-volition-and-love/logic-of-omnipotence/23E171C75CEC519A310A5766E96CFC08).

## 9. Epistemic status

**Current status:** conceptual formalization plus executable rule checks.  
**Machine-checked proof:** none.  
**Independent philosophical review:** not recorded.  
**Theological conclusion:** none.  
**K3 theorem or axiom changes:** none.
