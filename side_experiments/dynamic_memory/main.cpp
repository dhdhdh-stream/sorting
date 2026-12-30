// - memory predict has to be predict obs

// - track predict capability based on solution
//   - 1 off solution
//     - then 1 off 1 off, etc.

// - goal is to predict everything well
//   - so OK to start trying to predict perfectly from anywhere(?)
//     - and trying the next thing, and merging

// - can have multiple updates per step?
//   - but still doesn't handle where dimensionality is too little?

// - there's a way to save the data
// - there's a way to process the data
//   - but it's weird in that a change to the way data is saved has to be matched by a way to process
//     - otherwise, saved data won't be processed, and can't be evaluated how good it is

// - it's not like I can think in 4-dimensions
//   - I think in 3D, but can have many connected worlds

// - when evaluating/predicting obs, strictly use current location in memory, and some registers/globals maybe
//   - motion in memory can travel across connected worlds
//     - if obs significantly change, simply use different worlds and connect
//       - even if same world, works just the same

// - when predicting score, that's when you can do complex stuff across memory

// - like scopes/decision making, location is an assumption
//   - assume that the universe is made up of spots, and you exist in one spot at a time
//     - when you're in a particular spot, you tend to see similar things

// - maybe have similar assumption for "objects"?
//   - there are things that exist in one spot in the world
//     - you see similar things when you and the object are near together

// - you exist in one spot per world, but you can exist in multiple worlds at the same time
//   - multiple worlds also helps handle when dimensionality is greater than model dimensionality

// - solve sequence by sequence
// - sequence sequence probably has huge impact on what generalizations are reached
// - choose best generalization

// - use memory to predict impact of actions?
//   - if you can use memory to predict impact, should use memory to predict impact
//     - for evaluation, maybe just 1 step lookahead without obs?

// - experiment with world where there's a path that goes crazy
//   - disobeys common rules

// - still enable making updates to other locations
//   - even though when saving current, simply overwrite

// - update is only for the next time it's seen
//   - once it's actually hit, it's overwritten with true anyways
//   - so specific timing doesn't matter
//     - as long as updated before it's hit
//       - so for multiple updates, they need to combine?
// - to combine properly, later can't depend on early
//   - so just sum?
//   - probably can't depend on memory either
//     - has to depend on move and obs
//   - or have priority, and override

// - use slow dialup to help against dependencies

// - caring about updates messes up experiment evaluation
//   - update before moving
