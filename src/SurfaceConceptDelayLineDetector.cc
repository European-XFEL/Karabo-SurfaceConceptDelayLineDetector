/*
 * Author: karpicsi
 *
 * Created on November 23, 2026, 08:21 AM
 * from template 'minimal cpp' of Karabo 3.0.13
 *
 * This file is intended to be used together with Karabo:
 *
 * http://www.karabo.eu
 *
 * IF YOU REQUIRE ANY LICENSING AND COPYRIGHT TERMS, PLEASE ADD THEM HERE.
 * Karabo itself is licensed under the terms of the MPL 2.0 license.
 */

#include "SurfaceConceptDelayLineDetector.hh"

#include "karabo/data/schema/NodeElement.hh"
#include "karabo/data/schema/OverwriteElement.hh"
#include "karabo/data/schema/SimpleElement.hh"
#include "karabo/data/schema/TableElement.hh"
#include "karabo/data/schema/VectorElement.hh"
#include "karabo/data/types/Exception.hh"
#include "karabo/data/types/State.hh"
#include "karabo/data/types/Units.hh"
#include "karabo/net/EventLoop.hh"
#include "karabo/xms/SlotElement.hh"


namespace karabo {

    KARABO_REGISTER_FOR_CONFIGURATION(karabo::core::Device, SurfaceConceptDelayLineDetector)

    void SurfaceConceptDelayLineDetector::expectedParameters(karabo::data::Schema& expected) {
        // Define device schema here, i.e. properties, slots and Input-/OutputChannels
    }

    SurfaceConceptDelayLineDetector::SurfaceConceptDelayLineDetector(const karabo::data::Hash& config) : karabo::core::Device(config) {
        // If the device provides slots (remotely callable methods), add them here.
        // If they should be clickable from the GUI, they have to be added to the schema
        // in expectedParameters in addition.
        // KARABO_SLOT(slotFoo); // void slotFoo() should be a member function

        KARABO_INITIAL_FUNCTION(initialize);
    }


    SurfaceConceptDelayLineDetector::~SurfaceConceptDelayLineDetector() {}


    void SurfaceConceptDelayLineDetector::preReconfigure(karabo::data::Hash& incomingReconfiguration) {}


    void SurfaceConceptDelayLineDetector::postReconfigure() {}

    void SurfaceConceptDelayLineDetector::initialize() {
        // For any InputChannel (e.g. "input") defined in expectedParameters, register
        // a data processing function here. Signature of member function onData should be
        // void onData(const karabo::data::Hash& data, const karabo::xms::InputChannel::MetaData& meta)
        // KARABO_ON_DATA("input", onData);

        // TODO: add any initialization required after the device has been
        //       created with its starting config (e.g. connect to another
        //       device, start some background task, ...). Potentially lengthy
        //       operations should be performed in here, not in the device's
        //       constructor.
    }
} // namespace karabo
