// Vehicle::backupJustForces (unit main/Vehicle): not drafted yet.
// A straightforward field-by-field version scored 6/65; retail builds two 3-float temporaries on the stack at 0x00 and 0x10
// (the velocity delta and its scaled copy) and interleaves the loads of both force groups, so it needs the Point3 helpers.
