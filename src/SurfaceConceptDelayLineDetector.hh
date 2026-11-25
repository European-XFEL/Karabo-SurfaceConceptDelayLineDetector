/*
 * Copyright (C) European XFEL GmbH Schenefeld. All rights reserved.
 */

#ifndef SURFACECONCEPTDELAYLINEDETECTOR_HH
#define SURFACECONCEPTDELAYLINEDETECTOR_HH

#include <functional>
#include <thread>
#include "karabo/core/Device.hh"
#include <karabo/karabo.hpp>
#include "sctdc/scTDC.h"
#include "sctdc/scTDC_error_codes.h"
#include "version.hh"


namespace karabo {

    static unsigned int SIMULATION_MODE_BUFFER_SIZE = 90000; 

    class SurfaceConceptDelayLineDetector final : public karabo::core::Device {
       public:
        KARABO_CLASSINFO(SurfaceConceptDelayLineDetector, "SurfaceConceptDelayLineDetector", SURFACECONCEPTDELAYLINEDETECTOR_PACKAGE_VERSION)
        KARABO_CONFIGURATION_BASE_CLASS

        static void expectedParameters(karabo::data::Schema& expected);
        virtual void preDestruction() override;

        SurfaceConceptDelayLineDetector(const karabo::data::Hash& config);

        virtual ~SurfaceConceptDelayLineDetector();

       protected:
        int m_dd;         // device descriptor
        int m_pd_user_cb; // user callback pipe id

        unsigned int m_buffer_size;
        bool m_is_time_resolved = false;
        char error_description[ERRSTRLEN];
        size_t m_offset = 0;
        karabo::data::Timestamp m_last_time_stamp;
        bool m_write_stats = false;

        std::vector<unsigned short> m_vec_x;
        std::vector<unsigned short> m_vec_y;
        std::vector<unsigned long long> m_vec_t;
        std::vector<unsigned> m_vec_channel;
        std::vector<unsigned> m_vec_subdevice;
        std::vector<unsigned long long> m_vec_pulse_id;
        std::vector<unsigned long long> m_vec_pulse_id_subdevice_0;
        std::vector<unsigned long long> m_vec_pulse_id_subdevice_1;


       private:
        void requestScene(const karabo::data::Hash&);
        void initialize();
        void initTDC();
        void deinitTDC();
        void start();
        void stop();
        void reset();
        void clearIntegratedMeas();

        unsigned m_measurement_counter;
        unsigned m_integrated_meas;
        bool m_acquire_flag;
        std::vector<int>m_pipe_ids;
        std::vector<double> m_tdc_image;
        std::vector<double> m_tdc_histo;
        std::unique_ptr<sc_pipe_callbacks> pipe_callbacks;

        static void _s_on_end_of_measurement(void*);
        static void _s_on_dld_event(void*, const struct sc_DldEvent* const, size_t);
        static void _s_on_statistics(void*, const struct statistics_t*);

        void on_end_of_measurement();
        void on_dld_event(const struct sc_DldEvent* const, size_t);
        void on_statistics(const struct statistics_t*);
        int start_measurement(int);
        int wait_device_ready();
        void stop_measurement();
        void acquire_thread();
        void write_daq_output();
        void write_pipe_output(double tdc_binsize);
        void handle_error(int);
        void close_pipes();

    };

} // namespace karabo

#endif
