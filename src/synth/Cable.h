#ifndef SYNTH_CABLE_H
#define SYNTH_CABLE_H

#include "Port.h"

namespace synth {

class Module;

// Een kabel van een uitgang naar een ingang. Het rack bezit de modules (en dus de ports);
// een kabel wijst er enkel naar.
struct Cable
{
    Module *fromModule;
    Port *from;
    Module *toModule;
    Port *to;
};

} // namespace synth

#endif // SYNTH_CABLE_H
