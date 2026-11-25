/*
 * Copyright (C) European XFEL GmbH Schenefeld. All rights reserved.
 */
#include "SurfaceConceptDelayLineDetector.hh"
#include "scenes.hh"
#include <algorithm>
#include <filesystem>
#include <numeric>

using namespace std;
using namespace karabo::util;
using namespace karabo::data;

USING_KARABO_NAMESPACES;



namespace karabo {

    std::map<std::string, string> CONFIG_MAP{
        {"Static 1L", "tdc_gpx3_standard_1l.ini"},
        {"Static 4L", "tdc_gpx3_standard_4l.ini"},
        {"TimeResolved 1L", "tdc_gpx3_tr_1l.ini"},
        {"TimeResolved 4L", "tdc_gpx3_tr_4l.ini"},
        {"Simulation", "tdc_gpx3_sim.ini"}
    };

    std::map<std::string, bitsize_t> PIXEL_DEPTH_MAP{
        {"BS8", BS8}, {"BS16", BS16}, {"BS32", BS32}, {"BS64", BS64}, {"F32", F32}, {"F64", F64}
    };

    unsigned int bytes_per_pixel(bitsize_t pixel_depth) {
        switch (pixel_depth) {
            case BS8:
                return 1;
            case BS16:
                return 2;
            case BS32:
            case F32:
                return 4;
            case BS64:
            case F64:
                return 8;
            default:
                return 0;
        }
    }

    KARABO_REGISTER_FOR_CONFIGURATION(karabo::core::Device, SurfaceConceptDelayLineDetector)

    void SurfaceConceptDelayLineDetector::expectedParameters(karabo::data::Schema& expected) {
        OVERWRITE_ELEMENT(expected)
              .key("state")
              .setNewOptions(State::INIT, State::OFF, State::ON, State::ACQUIRING, State::ERROR)
              .setNewDefaultValue(State::OFF)
              .commit();

        STRING_ELEMENT(expected)
              .key("configType")
              .displayedName("Configuration")
              .assignmentOptional()
              .defaultValue("Static 1L")
              .options({"Static 1L", "Static 4L", "TimeResolved 1L", "TimeResolved 4L", "Simulation"})
              .allowedStates(State::OFF)
              .reconfigurable()
              .commit();

        // In static mode we expect a continous exposure and large number of
        // electrons hitting the detector.
        // In time resolved mode measurements are triggered by fel and are 
        // with shorter resulting with less hits per measurement

        UINT32_ELEMENT(expected)
              .key("bufferSizeStatic")
              .displayedName("Static Mode Buffer Size")
              .assignmentOptional()
              .defaultValue(50000)
              .allowedStates(State::OFF)
              .minInc(100)
              .maxInc(1000000)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(expected)
              .key("bufferSizeTimeResolved")
              .displayedName("Time Resolved Mode Buffer Size")
              .assignmentOptional()
              .defaultValue(2000)
              .allowedStates(State::OFF)
              .minInc(100)
              .maxInc(1000000)
              .reconfigurable()
              .commit();

        SLOT_ELEMENT(expected)
              .key("initTDC")
              .displayedName("Initialize")
              .description("Initialize TDC")
              .allowedStates(State::OFF)
              .commit();

        SLOT_ELEMENT(expected)
              .key("deinitTDC")
              .displayedName("Deinitialize")
              .description("Deinitialize TDC")
              .allowedStates(State::ON)
              .commit();

        UINT32_ELEMENT(expected)
              .key("exposureTime")
              .displayedName("Exposure Time")
              .assignmentOptional()
              .defaultValue(100)
              .minInc(1)
              .maxInc(10000)
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::MILLI)
              .allowedStates(State::ON)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(expected)
              .key("numMeasurements")
              .displayedName("Number of Measurements")
              .assignmentOptional()
              .defaultValue(100)
              .minInc(1)
              .maxInc(10000)
              .allowedStates(State::ON)
              .reconfigurable()
              .commit();

        BOOL_ELEMENT(expected)
              .key("continuousMode")
              .displayedName("Continuous Mode")
              .description("Run measurements in continuous mode.")
              .assignmentOptional()
              .defaultValue(true)
              .allowedStates(State::ON)
              .reconfigurable()
              .commit();

        SLOT_ELEMENT(expected).key("start").displayedName("Start").allowedStates(State::ON).commit();

        SLOT_ELEMENT(expected).key("stop").displayedName("Stop").allowedStates(State::ACQUIRING).commit();

        SLOT_ELEMENT(expected).key("reset").displayedName("Reset").allowedStates(State::ERROR).commit();

        // SLOT_ELEMENT(expected).key("getThreeD").displayedName("Get 3D").allowedStates(State::ACQUIRING).commit();

        UINT32_ELEMENT(expected)
              .key("numMeasurementsDone")
              .displayedName("Number of Measurements Done")
              .readOnly()
              .defaultValue(0)
              .commit();

        Schema pipeSettingsRow;

        BOOL_ELEMENT(pipeSettingsRow)
              .key("enabled")
              .displayedName("Enabled")
              .assignmentOptional()
              .defaultValue(true)
              .reconfigurable()
              .commit();

        STRING_ELEMENT(pipeSettingsRow)
              .key("name")
              .displayedName("Name")
              .assignmentOptional()
              .defaultValue("XY")
              .reconfigurable()
              .commit();

        STRING_ELEMENT(pipeSettingsRow)
              .key("type")
              .displayedName("Type")
              .options({"XY", "XT", "YT", "Histogram"})
              .assignmentOptional()
              .defaultValue("XY")
              .reconfigurable()
              .commit();

        STRING_ELEMENT(pipeSettingsRow)
              .key("pixelDepth")
              .displayedName("Pixel Depth")
              .options({"BS8", "BS16", "BS32", "BS64", "F32", "F64"})
              .assignmentOptional()
              .defaultValue("BS32")
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(pipeSettingsRow)
              .key("modulo")
              .displayedName("Modulo")
              .assignmentOptional()
              .defaultValue(0)
              .reconfigurable()
              .commit();

        INT32_ELEMENT(pipeSettingsRow)
              .key("channel")
              .displayedName("Channel")
              .assignmentOptional()
              .defaultValue(-1)
              .minInc(-1)
              .reconfigurable()
              .commit();

        VECTOR_INT32_ELEMENT(pipeSettingsRow)
              .key("xyOffset")
              .displayedName("XY Offset")
              .assignmentOptional()
              .defaultValue({0, 0})
              .minSize(2)
              .maxSize(2)
              .reconfigurable()
              .commit();

        VECTOR_UINT32_ELEMENT(pipeSettingsRow)
              .key("xySize")
              .displayedName("XY Size")
              .assignmentOptional()
              .defaultValue({494, 494})
              .minSize(2)
              .maxSize(2)
              .reconfigurable()
              .commit();

        DOUBLE_ELEMENT(pipeSettingsRow).key("tOffset")
              .displayedName("T Offset")
              .assignmentOptional().defaultValue(0.)
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::NANO)
              .reconfigurable()
              .commit();

        DOUBLE_ELEMENT(pipeSettingsRow).key("tSize")
              .displayedName("T Size")
              .assignmentOptional().defaultValue(10.)
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::NANO)
              .reconfigurable()
              .commit();

        const std::vector<unsigned int> binningOptions = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144, 524288};
        UINT32_ELEMENT(pipeSettingsRow).key("binningX")
              .displayedName("Binning X")
              .assignmentOptional().defaultValue(8)
              .options(binningOptions)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(pipeSettingsRow).key("binningY")
              .displayedName("Binning Y")
              .assignmentOptional().defaultValue(8)
              .options(binningOptions)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(pipeSettingsRow).key("binningT")
              .displayedName("Binning T")
              .assignmentOptional().defaultValue(524288)
              .options(binningOptions)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(pipeSettingsRow)
              .key("accumulation")
              .displayedName("Accumulation")
              .assignmentOptional()
              .defaultValue(0)
              .maxInc(100000)
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::MILLI)
              .reconfigurable()
              .commit();

        INT32_ELEMENT(pipeSettingsRow)
              .key("readTimeout")
              .displayedName("Pipe Read Timeout")
              .assignmentOptional()
              .defaultValue(1000)
              .minInc(1)
              .maxInc(10000)
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::MILLI)
              .reconfigurable()
              .commit();

        TABLE_ELEMENT(expected).key("pipeSettings")
              .displayedName("Pipe Settings")
              .description("Defines pipe settings")
              .setColumns(pipeSettingsRow)
              .assignmentOptional()
              .defaultValue(std::vector<karabo::data::Hash>())
              .allowedStates(State::OFF)
              .reconfigurable()
              .commit();
    
        DOUBLE_ELEMENT(expected).key("imageScale")
              .displayedName("Image Scale")
              .assignmentOptional().defaultValue(1000.)
              .reconfigurable()
              .commit();

        NODE_ELEMENT(expected).key("stats").displayedName("Statistics").commit();

        UINT32_ELEMENT(expected)
              .key("stats.nEvents")
              .displayedName("Num Events")
              .description("Number of events in last measurement.")
              .readOnly()
              .commit();

        DOUBLE_ELEMENT(expected)
              .key("stats.bufferUsed")
              .displayedName("Buffer Used")
              .unit(Unit::PERCENT)
              .readOnly()
              .commit();

        UINT32_ELEMENT(expected).key("stats.dldEvents").displayedName("DLD Events on CPU").readOnly().commit();

        UINT32_ELEMENT(expected).key("stats.fpgaEvents").displayedName("DLD Events on FPGA").readOnly().commit();

        UINT32_ELEMENT(expected)
              .key("stats.fpgaROIEvents")
              .displayedName("DLD Events on FPGA in ROI")
              .readOnly()
              .commit();

        UINT32_ELEMENT(expected).key("stats.maxCounts").displayedName("Max counts").readOnly().commit();

        UINT32_ELEMENT(expected).key("stats.countsPerSec").displayedName("Counts per Second").readOnly().commit();

        DOUBLE_ELEMENT(expected).key("stats.ratio").displayedName("Ratio").readOnly().commit();

        VECTOR_UINT32_ELEMENT(expected).key("stats.countsRead").displayedName("Counts Read").readOnly().commit();

        VECTOR_UINT32_ELEMENT(expected).key("stats.countsRec").displayedName("Counts Received").readOnly().commit();

        DOUBLE_ELEMENT(expected)
              .key("stats.binSize")
              .displayedName("Bin Size")
              .unit(Unit::SECOND)
              .metricPrefix(MetricPrefix::NANO)
              .readOnly()
              .commit();

        UINT32_ELEMENT(expected)
              .key("numMeasToIntegrate")
              .displayedName("Running Average Window")
              .description("Sets the weight of each new measurement to 1 / "
                           "window. No average is done when selecting one.")
              .assignmentOptional()
              .defaultValue(1000)
              .minInc(1)
              .maxInc(10000)
              .allowedStates(State::ON, State::OFF)
              .reconfigurable()
              .commit();

        UINT32_ELEMENT(expected)
              .key("numIntegratedMeas")
              .displayedName("Integrated Measurements")
              .description("Measurements accumulated since the last reset, "
                           "capped at the running average window")
              .readOnly()
              .defaultValue(0)
              .commit();

        BOOL_ELEMENT(expected)
              .key("resetIntegratedMeas")
              .displayedName("Reset Integrated Measurements")
              .description("Restart the running average after the configured "
                           "number of measurements")
              .assignmentOptional()
              .defaultValue(false)
              .reconfigurable()
              .commit();

        SLOT_ELEMENT(expected).key("clearIntegratedMeas").displayedName("Clear Integrated Measurements").commit();

        VECTOR_STRING_ELEMENT(expected).key("availableScenes")
              .displayedName("Available Scenes")
              .setSpecialDisplayType(KARABO_SCHEMA_DISPLAY_TYPE_SCENES)
              .readOnly().defaultValue(std::vector<std::string>{"scene", "pipe_scene"})
              .commit();

        Schema daqData;
        NODE_ELEMENT(daqData)
              .key("data")
              .displayedName("Data")
              .description("An intermediate node needed by DAQ")
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.x")
              .displayedName("X")
              .dtype(Types::UINT16)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.y")
              .displayedName("Y")
              .dtype(Types::UINT16)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.t")
              .displayedName("Time")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.subdevice")
              .displayedName("Subdevice")
              .dtype(Types::UINT32)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.channel")
              .displayedName("Channel")
              .dtype(Types::UINT32)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.starterCounter")
              .displayedName("Pulse ID")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.pulseIDSubDevice0")
              .displayedName("Pulse ID Subdevice 0")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.pulseIDSubDevice1")
              .displayedName("Pulse ID Subdevice 1")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({6000}))
              .commit();

	OUTPUT_CHANNEL(expected).key("daqOutput").displayedName("DAQ Output").dataSchema(daqData).commit();
    }

    SurfaceConceptDelayLineDetector::SurfaceConceptDelayLineDetector(const karabo::data::Hash& config)
        : karabo::core::Device(config)
        , m_buffer_size(0)
        , m_offset(0)
        , m_measurement_counter(0)
        , m_integrated_meas(0)
        , m_acquire_flag(false){

        KARABO_INITIAL_FUNCTION(initialize);

        KARABO_SLOT(initTDC);
        KARABO_SLOT(deinitTDC);
        KARABO_SLOT(start);
        KARABO_SLOT(stop);
        KARABO_SLOT(reset);
        KARABO_SLOT(clearIntegratedMeas);
        KARABO_SLOT(requestScene, karabo::data::Hash);
    }

    SurfaceConceptDelayLineDetector::~SurfaceConceptDelayLineDetector() {
        // Without these two lines we have memory leak
        stop_measurement();
        close_pipes();
    }

    void SurfaceConceptDelayLineDetector::preDestruction() {
        EventLoop::removeThread();
    }

    void SurfaceConceptDelayLineDetector::initialize() {
        EventLoop::addThread();
    }


    void SurfaceConceptDelayLineDetector::requestScene(const karabo::data::Hash& params) {
        Hash result("type", "deviceScene", "origin", this->getInstanceId());
        Hash& payload = result.bindReference<Hash>("payload");
        const std::string& scene_name = params.get<std::string>("name");

        payload.set("success", true);
        
        if (scene_name == "scene") {
            payload.set("data", getMainScene(this->getInstanceId()));
        }
        else if (scene_name == "pipe_scene") {
            payload.set("data", getPipesScene(this->getInstanceId()));
        }
        payload.set("name", scene_name);
        this->reply(result);
    }

    void SurfaceConceptDelayLineDetector::_s_on_end_of_measurement(void* p) {
        reinterpret_cast<SurfaceConceptDelayLineDetector*>(p)->on_end_of_measurement();
    }

    void SurfaceConceptDelayLineDetector::_s_on_dld_event(void* p, const struct sc_DldEvent* const e, size_t s) {
        reinterpret_cast<SurfaceConceptDelayLineDetector*>(p)->on_dld_event(e, s);
    }

    void SurfaceConceptDelayLineDetector::_s_on_statistics(void* p, const struct statistics_t* s) {
        reinterpret_cast<SurfaceConceptDelayLineDetector*>(p)->on_statistics(s);
    }

    void SurfaceConceptDelayLineDetector::on_dld_event(const struct sc_DldEvent* const event_array, size_t event_array_len) {
        
        if (m_offset + event_array_len > m_buffer_size) {
            const std::string msg("Warning: Unable to store dld events in buffer. Increase the buffer size.");
            if (this->get<string>("status") != msg) {
                this->set("status", msg);
            }
            return;
        }

        if (m_is_time_resolved && m_offset > 0) {
           return;
        }

        unsigned d0 = 0;
        unsigned d1 = 0;
        for (size_t i = 0; i < event_array_len; i++) {
            m_vec_x[m_offset + i] = event_array[i].dif1;
            m_vec_y[m_offset + i] = event_array[i].dif2;
            m_vec_t[m_offset + i] = event_array[i].sum;
            m_vec_channel[m_offset + i] = event_array[i].channel;
            m_vec_subdevice[m_offset + i] = event_array[i].subdevice;
            m_vec_pulse_id[m_offset + i] = event_array[i].start_counter;
            if (event_array[i].subdevice == 0) {
                m_vec_pulse_id_subdevice_0[m_offset + d0] = event_array[i].start_counter;
                ++d0;
            }
            if (event_array[i].subdevice == 1) {
                m_vec_pulse_id_subdevice_1[m_offset + d1] = event_array[i].start_counter;
                ++d1;
            }
        }
        
        m_offset = m_offset + event_array_len;
    }

    void SurfaceConceptDelayLineDetector::on_end_of_measurement() {
        Timestamp current_time_stamp = this->getActualTimestamp();
        const unsigned long long last_tid = m_last_time_stamp.getTid();
        const unsigned long long curr_tid = current_time_stamp.getTid();

        if (curr_tid != last_tid || m_is_time_resolved) {
            this->write_daq_output();
            m_write_stats = true;
            if (m_offset > 0) {
                std::fill(m_vec_x.begin(), m_vec_x.end(), 0);
                std::fill(m_vec_y.begin(), m_vec_y.end(), 0);
                std::fill(m_vec_t.begin(), m_vec_t.end(), 0);
                std::fill(m_vec_channel.begin(), m_vec_channel.end(), 0);
                std::fill(m_vec_subdevice.begin(), m_vec_subdevice.end(), 0);
                std::fill(m_vec_pulse_id.begin(), m_vec_pulse_id.end(), 0);
                std::fill(m_vec_pulse_id_subdevice_0.begin(), m_vec_pulse_id_subdevice_0.end(), 0);
                std::fill(m_vec_pulse_id_subdevice_1.begin(), m_vec_pulse_id_subdevice_1.end(), 0);
                m_offset = 0;
            }
            m_last_time_stamp = this->getActualTimestamp();
        }
    }

    void SurfaceConceptDelayLineDetector::on_statistics(const struct statistics_t* stat) {
        if (m_write_stats) {
        	std::vector<unsigned int> counts_read(&stat->counts_read[0][0], &stat->counts_read[0][15]);
	        std::vector<unsigned int> counts_received(&stat->counts_received[0][0], &stat->counts_received[0][15]);
	        const unsigned max_counts = *max_element(counts_read.begin(), counts_read.end());
	        double ratio = 0.;
        	const unsigned counts_per_sec = accumulate(counts_read.begin(), counts_read.end(), 0.0) / 4 / this->get<unsigned int>("exposureTime") * 1000;

	        Hash h;
        	h.set("numMeasurementsDone", m_measurement_counter + 1);
	        h.set("numIntegratedMeas", m_integrated_meas);
	        h.set("stats.nEvents", (unsigned int)m_offset);
        	h.set("stats.dldEvents", stat->events_found[0]);
	        h.set("stats.fpgaEvents", stat->events_received[0]);
	        h.set("stats.fpgaROIEvents", stat->events_in_roi[0]);
	        h.set("stats.countsRead", counts_read);
        	h.set("stats.countsRec", counts_received);
	        h.set("stats.countsPerSec", counts_per_sec);
        	h.set("stats.maxCounts", max_counts);
	        if (max_counts > 0) {
        	    ratio = (double)stat->events_found[0] / max_counts;
	        }
        	h.set("stats.ratio", ratio);
	        h.set("stats.bufferUsed", 100. * m_offset / m_buffer_size);
        	this->set(h);
                m_write_stats = false;
        }
    }

    void SurfaceConceptDelayLineDetector::initTDC() {
        // Check if pipe names are unique
        const std::vector<Hash> pipeSettings = this->get<std::vector<Hash> >("pipeSettings");

        std::vector <string> pipe_names;
        for (const Hash& row : pipeSettings) {
            pipe_names.push_back(row.get<std::string>("name"));
        }

        const std::set<std::string> s(pipe_names.begin(), pipe_names.end());
        if (s.size() != pipe_names.size()) {
            this->set("status", "Duplicate pipe names found");
            this->updateState(State::ERROR);
            return;
	    }

        // Init TDC
        m_dd = -1;
        std::filesystem::path var_dir(std::filesystem::current_path());
        const std::string file_path = var_dir.string() + "/" + CONFIG_MAP[get<string>("configType")];

        if (!std::filesystem::exists(file_path)) {
            KARABO_LOG_FRAMEWORK_INFO << "Config file " << file_path << " does not exist";
            this->set("status", "Config file " + file_path + " does not exist");
            this->updateState(State::ERROR);
            return;
        }

        m_dd = sc_tdc_init_inifile(file_path.c_str());
        if (m_dd < 0) {
            handle_error(m_dd);
            return;
        }

        // Connect callbacks
        sc_pipe_callback_params_t cb_params;
        pipe_callbacks = std::make_unique<sc_pipe_callbacks>();
        cb_params.callbacks = pipe_callbacks.get(); // gets raw pointer out of std::unique_ptr
        cb_params.callbacks->priv = reinterpret_cast<void*>(this);
        cb_params.callbacks->end_of_measure = SurfaceConceptDelayLineDetector::_s_on_end_of_measurement;
        cb_params.callbacks->dld_event = SurfaceConceptDelayLineDetector::_s_on_dld_event;
        cb_params.callbacks->statistics = SurfaceConceptDelayLineDetector::_s_on_statistics;

        // Open user callback pipe
        m_pd_user_cb = sc_pipe_open2(m_dd, USER_CALLBACKS, reinterpret_cast<void*>(&cb_params));
        if (m_pd_user_cb < 0) {
            handle_error(m_pd_user_cb);
            close_pipes();
            return;
        }

        // Get bin size
        double tdc_binsize = 0;
        const int ret_code = sc_tdc_get_binsize2(m_dd, &tdc_binsize);
        if (ret_code < 0) { // an error occured
            handle_error(ret_code);
            close_pipes();
            return;
        }

        // Define and inject output schema based on defined pipes
        Schema pipeSchema;
        Schema pipeData;
        NODE_ELEMENT(pipeData).key("data").displayedName("Data").commit();

        unsigned pipe_index = 0;
        int pipe_id;
        unsigned long image_vector_size = 0;
        unsigned long long histogram_vector_size = 0;

        for (const Hash& row : pipeSettings) {
            if (row.get<bool>("enabled")){

                const std::string pipe_type = row.get<std::string>("type");
                std::string name = boost::algorithm::to_lower_copy(row.get<std::string>("name"));
                const std::string pixel_depth = row.get<std::string>("pixelDepth");
                const bitsize_t depth = PIXEL_DEPTH_MAP[pixel_depth];
                const std::vector<int> xy_offset = row.get<std::vector<int> >("xyOffset");
                const std::vector<unsigned> xy_size = row.get<std::vector<unsigned> >("xySize");

                // In the table to define pipes T size offset and size is defined in nanoseconds
                // To open a pipe convert nanosec. to time bins
                const double t_offset_ns = row.get<double>("tOffset");
                const double t_size_ns = row.get<double>("tSize");
                const long long t_offset_bin = t_offset_ns / tdc_binsize / row.get<unsigned int>("binningT");
                const long long unsigned int t_size_bin = t_size_ns / tdc_binsize;
                const unsigned long long t_vector_size = t_size_bin / row.get<unsigned int>("binningT");

                // Verify time dimension for time resolved pipes
                if (pipe_type != "XY" && t_vector_size == 0) {
                    this->set("status", "Resolved time dimension is 0 for pipe " + name + ". Increase the T Size or reduce the Binning T");
                    this->updateState(State::ERROR);
                    close_pipes();
                    return;
                }

                if (pipe_type == "Histogram") {
                    VECTOR_DOUBLE_ELEMENT(pipeData)
                    .key("data." + name)
                    .displayedName(name)
                    .readOnly()
                    .commit();

                    VECTOR_DOUBLE_ELEMENT(pipeData)
                    .key("data." + name + "X")
                    .displayedName(name + " X")
                    .unit(Unit::SECOND)
                    .metricPrefix(MetricPrefix::NANO)
                    .readOnly()
                    .commit();

                    if ((histogram_vector_size + t_vector_size) > std::numeric_limits<unsigned long long>::max()) {
                        close_pipes();
                        std::string msg = "Error: Unable to initialize histogram pipes. Total size is exceeding the Uint64 data type";
                        KARABO_LOG_ERROR << msg;
                        this->set("status", msg);
                        this->updateState(State::ERROR);
                        return;
                    }

                    histogram_vector_size += t_vector_size;
                }
                else {
                    std::vector<unsigned long long> dims = {0, 0};
                    if (pipe_type == "XY") {
                        dims = {xy_size[0], xy_size[1]};
                    }
                    else if (pipe_type == "XT") {
                        dims = {xy_size[0], t_vector_size};
                    }
                   else if (pipe_type == "YT") {
                        dims = {xy_size[1], t_vector_size};
                    }

                    const unsigned long long mem_size = dims[0] * dims[1] * bytes_per_pixel(depth) / 1024 / 1024;
                    KARABO_LOG_INFO << "Estimated memory size for pipe " << name << ": " << mem_size << " MB";
                    if (mem_size > 1024) {
                        std::string msg = "Error: Unable to initialize pipe '" + name + "'. Estimated memory allocation " + std::to_string(mem_size) + " exceeds 1 GB";
                        KARABO_LOG_ERROR << msg;
                        this->set("status", msg);
                        this->updateState(State::ERROR);
                        return;
                    }
                    IMAGEDATA_ELEMENT(pipeData)
                    .key("data." + name)
                    .displayedName(name)
                    .setDimensions(dims)
                    .setEncoding(Encoding::GRAY)
                    .setType(Types::DOUBLE)
                    .commit();

                    VECTOR_DOUBLE_ELEMENT(pipeData)
                    .key("data." + name + "X")
                    .displayedName(name + " X")
                    .readOnly()
                    .commit();

                    VECTOR_DOUBLE_ELEMENT(pipeData)
                    .key("data." + name + "Y")
                    .displayedName(name + " Y")
                    .readOnly()
                    .commit();

                    image_vector_size += dims[0] * dims[1];
                }

                if (pipe_type == "XY") {
                    // Open XY image pipe
                    struct sc_pipe_dld_image_xy_params_t xy_prms;
                    memset(&xy_prms, 0, sizeof(xy_prms));
                    xy_prms.depth = depth;
                    xy_prms.channel = row.get<int>("channel");
                    xy_prms.modulo = row.get<unsigned int>("modulo");
                    xy_prms.binning = {row.get<unsigned int>("binningX"), row.get<unsigned int>("binningY"), row.get<unsigned int>("binningT")};
                    xy_prms.roi = {{xy_offset[0], xy_offset[1], t_offset_bin}, {xy_size[0], xy_size[1], t_size_bin}};
                    xy_prms.accumulation_ms = row.get<unsigned int>("accumulation");
                    xy_prms.allocator_owner = nullptr;

                    pipe_id = sc_pipe_open2(m_dd, DLD_IMAGE_XY, (void*)&xy_prms);
                    if (pipe_id < 0) { // check for an error
                        handle_error(pipe_id);
                        close_pipes();
                        return;
                    }

                } else if (pipe_type == "XT") {
                    // Open XT image pipe
                    struct sc_pipe_dld_image_xt_params_t xt_prms;
                    memset(&xt_prms, 0, sizeof(xt_prms));
                    xt_prms.depth = depth;
                    xt_prms.channel = row.get<int>("channel");
                    xt_prms.modulo = row.get<unsigned int>("modulo");
                    xt_prms.binning = {row.get<unsigned int>("binningX"), row.get<unsigned int>("binningY"), row.get<unsigned int>("binningT")};
                    xt_prms.roi = {{xy_offset[0], xy_offset[1], t_offset_bin}, {xy_size[0], xy_size[1], t_size_bin}};
                    xt_prms.accumulation_ms = row.get<unsigned int>("accumulation");

                    pipe_id = sc_pipe_open2(m_dd, DLD_IMAGE_XT, (void*)&xt_prms);
                    if (pipe_id < 0) { // check for an error
                        handle_error(pipe_id);
                        close_pipes();
                        return;
                    }

                } else if (pipe_type == "YT") {
                    // Open YT image pipe
                    struct sc_pipe_dld_image_yt_params_t yt_prms;
                    memset(&yt_prms, 0, sizeof(yt_prms));
                    yt_prms.depth = depth;
                    yt_prms.channel = row.get<int>("channel");
                    yt_prms.modulo = row.get<unsigned int>("modulo");
                    yt_prms.binning = {row.get<unsigned int>("binningX"), row.get<unsigned int>("binningY"), row.get<unsigned int>("binningT")};
                    yt_prms.roi = {{xy_offset[0], xy_offset[1], t_offset_bin}, {xy_size[0], xy_size[1], t_size_bin}};
                    yt_prms.accumulation_ms = row.get<unsigned int>("accumulation");

                    pipe_id = sc_pipe_open2(m_dd, DLD_IMAGE_YT, (void*)&yt_prms);
                    if (pipe_id < 0) { // check for an error
                        handle_error(pipe_id);
                        close_pipes();
                        return;
                    }
                }
                else if (pipe_type == "Histogram") {
                    struct sc_pipe_dld_sum_histo_params_t histo_params;
                    histo_params.depth = depth;
                    histo_params.channel = row.get<int>("channel");
                    histo_params.modulo = row.get<unsigned int>("modulo");
                    histo_params.accumulation_ms = row.get<unsigned int>("accumulation");
                    histo_params.allocator_owner = nullptr;
                    histo_params.allocator_cb = nullptr;
                    pipe_id = sc_pipe_open2(m_dd, DLD_SUM_HISTO, (void *)&histo_params);

                    if (pipe_id < 0) { //pipe_id contains error code
                        handle_error(pipe_id);
                        close_pipes();
                        return;
                    }
                }
                m_pipe_ids.resize(m_pipe_ids.size() + 1);
                m_pipe_ids[pipe_index] = pipe_id;
                pipe_index++;
            }
            m_tdc_image.resize(image_vector_size, 0);
            m_tdc_histo.resize(histogram_vector_size, 0);
        }

        OUTPUT_CHANNEL(pipeSchema).key("output").displayedName("Pipe Output").dataSchema(pipeData).commit();
        this->updateSchema(pipeSchema);

        Hash h;
        // Check if the buffer size is not to small
        const std::string& config_type = this->get<std::string>("configType");
        m_is_time_resolved = false;
        if (config_type == "Static 1L" || config_type == "Static 4L") {
            m_buffer_size = this->get<unsigned int>("bufferSizeStatic");
        }
        else if (config_type == "TimeResolved 1L" || config_type == "TimeResolved 4L") {
            m_buffer_size = this->get<unsigned int>("bufferSizeTimeResolved");
            m_is_time_resolved = true;
        }
        else {
            m_buffer_size = SIMULATION_MODE_BUFFER_SIZE;
        }

        m_vec_x.resize(m_buffer_size, 0);
        m_vec_y.resize(m_buffer_size, 0);
        m_vec_t.resize(m_buffer_size, 0);
        m_vec_channel.resize(m_buffer_size, 0);
        m_vec_subdevice.resize(m_buffer_size, 0);
        m_vec_pulse_id.resize(m_buffer_size, 0);
        m_vec_pulse_id_subdevice_0.resize(m_buffer_size, 0);
        m_vec_pulse_id_subdevice_1.resize(m_buffer_size, 0);

        // Define and inject daqOutput schema
        Schema daqSchema;
        Schema daqData;
        NODE_ELEMENT(daqData)
              .key("data")
              .displayedName("Data")
              .description("An intermediate node needed by DAQ")
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.x")
              .displayedName("X")
              .dtype(Types::UINT16)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.y")
              .displayedName("Y")
              .dtype(Types::UINT16)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.t")
              .displayedName("Time")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.subdevice")
              .displayedName("Sub Device")
              .dtype(Types::UINT32)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.channel")
              .displayedName("Channel")
              .dtype(Types::UINT32)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.starterCounter")
              .displayedName("Pulse ID")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.pulseIDSubDevice0")
              .displayedName("Pulse ID Sub Device 0")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        NDARRAY_ELEMENT(daqData)
              .key("data.pulseIDSubDevice1")
              .displayedName("Pulse ID Sub Device 1")
              .dtype(Types::UINT64)
              .shape(std::vector<unsigned long long>({m_buffer_size}))
              .commit();

        OUTPUT_CHANNEL(daqSchema).key("daqOutput").displayedName("DAQ Output").dataSchema(daqData).commit();
        this->appendSchema(daqSchema, true);

        m_last_time_stamp = this->getActualTimestamp();
 
        h.set("status", "TDC initialized");
        h.set("stats.binSize", tdc_binsize);
        this->set(h);
        this->updateState(State::ON);
    }

    void SurfaceConceptDelayLineDetector::deinitTDC() {
        // close the pipe (this invalidates the image pointer) and the device
        close_pipes();
        KARABO_LOG_FRAMEWORK_INFO << "TDC deinitialized";
        this->set("status", "TDC deinitialized");
        this->updateState(State::OFF);
    }

    void SurfaceConceptDelayLineDetector::close_pipes() {
        if (m_pd_user_cb > -1) {
            sc_pipe_close2(m_dd, m_pd_user_cb);
        }

        for(auto itr:m_pipe_ids)
            sc_pipe_close2(m_dd, itr);
        
        if (m_dd > -1) {
            sc_tdc_deinit2(m_dd);
            m_dd = -1;
        }

    }

    void SurfaceConceptDelayLineDetector::write_daq_output() {
        Hash data;
        Hash& node = data.bindReference<Hash>("data");
        const Dims shape(m_buffer_size);
        node.set("x", NDArray(&m_vec_x[0], m_buffer_size, shape));
        node.set("y", NDArray(&m_vec_y[0], m_buffer_size, shape));
        node.set("t", NDArray(&m_vec_t[0], m_buffer_size, shape));
        node.set("channel", NDArray(&m_vec_channel[0], m_buffer_size, shape));
        node.set("subdevice", NDArray(&m_vec_subdevice[0], m_buffer_size, shape));
        node.set("starterCounter", NDArray(&m_vec_pulse_id[0], m_buffer_size, shape));
        node.set("pulseIDSubDevice0", NDArray(&m_vec_pulse_id_subdevice_0[0], m_buffer_size, shape));
        node.set("pulseIDSubDevice1", NDArray(&m_vec_pulse_id_subdevice_1[0], m_buffer_size, shape));
        this->writeChannel("daqOutput", data);
    }

    void SurfaceConceptDelayLineDetector::write_pipe_output(double bin_size) {
        // The following sc_pipe_read2(...) call blocks (waits) until the measurement
        // is finished. The image variable is set to the image data buffer, allocated
        // by the library ("internal memory allocation"). The size of the image buffer
        // in bytes is roi_x  * roi_y * 4, in this example 512 * 512 * 4 (see prms.roi
        // and prms.depth settings).
        // Deallocation happens when the next call to sc_pipe_read2(), sc_pipe_close2()
        // or sc_tdc_deinit2() is made.

        if (m_pipe_ids.size() == 0) {
            return;
        }
        const unsigned integration_window = this->get<unsigned>("numMeasToIntegrate");
        if (this->get<bool>("resetIntegratedMeas") && m_integrated_meas >= integration_window) {
            this->clearIntegratedMeas();
        }

        Hash data;
        Hash& node = data.bindReference<Hash>("data");
        const std::vector<Hash> pipeSettings = this->get<std::vector<Hash> >("pipeSettings");
        const double tau = 1.0 / integration_window;
        const double image_scale = this->get<double>("imageScale");

        int ret_code = 0;
        int pipe_index = 0;
        unsigned long long image_offset = 0;
        unsigned long long histogram_offset = 0;

        for (const Hash& row : pipeSettings) {
            if (row.get<bool>("enabled")){
                const std::string pipe_type = row.get<std::string>("type");
                const std::string name = boost::algorithm::to_lower_copy(row.get<std::string>("name"));
                const std::vector<unsigned> xy_size = row.get<std::vector<unsigned> >("xySize");
                const double t_offset_ns = row.get<double>("tOffset");
                const double t_size = row.get<double>("tSize");
                const unsigned long long t_vector_size = t_size / bin_size / row.get<unsigned int>("binningT");
                const int read_timeout = row.get<int>("readTimeout");

                if (pipe_type == "Histogram") {
                    // After the call
                    // tdc_histo pointer will point to the histogram data. The buffer for the
                    // histogram data will be allocated by an internal allocator and will be
                    // destroyed during the next call to sc_pipe_read2.
                    // -1 in the last argument means to wait infinitely (2^32 milliseconds).
                    const unsigned int* tdc_histo;
                    const Dims histo_shape(t_vector_size);
                    ret_code = sc_pipe_read2(m_dd, m_pipe_ids[pipe_index], (void **) &tdc_histo, read_timeout);

                    if (ret_code > -1) {
                        for (unsigned long long i = 0; i < t_vector_size; ++i) {
                            m_tdc_histo[i + histogram_offset] = tau * double(tdc_histo[i]) + (1.0 - tau) * double(m_tdc_histo[i + histogram_offset]);
                        }
                    }
                    std::vector<double> subvector = {m_tdc_histo.begin() + histogram_offset, m_tdc_histo.begin() + histogram_offset + t_vector_size};
                    node.set(name, subvector);
                    histogram_offset += t_vector_size;

                    std::vector<double> histo_x(t_vector_size);
                    for (unsigned i = 0; i < t_vector_size; ++i) {
                        histo_x[i] = t_offset_ns + double(t_size) / t_vector_size * i;
                    }
                    node.set(name + "X", histo_x);
                }
                else {
                    std::vector<unsigned long long> dims = {0, 0};
                    if (pipe_type == "XY") {
                        dims = {xy_size[0], xy_size[1]};
                    }
                    else if (pipe_type == "XT") {
                        dims = {xy_size[0], t_vector_size};
                    }
    		        else if (pipe_type == "YT") {
                        dims = {xy_size[1], t_vector_size};
                    }

                    const uint32_t* tdc_image;
                    const std::string pixel_depth = row.get<std::string>("pixelDepth");
                    ret_code = sc_pipe_read2(m_dd, m_pipe_ids[pipe_index], (void **) &tdc_image, read_timeout);

                    if (ret_code > -1) {
                        for (unsigned long long i=0; i<dims[0] * dims[1]; ++i) {
                            m_tdc_image[i + image_offset] =  tau * tdc_image[i] * image_scale + (1.0 - tau) * m_tdc_image[i + image_offset];
                        }
                    }

                    const Dims image_shape(dims[0], dims[1]);
                    const karabo::data::NDArray img_array(&m_tdc_image[image_offset], dims[0] * dims[1], image_shape);
                    const karabo::xms::ImageData image_data(img_array, xms::Encoding::GRAY, PIXEL_DEPTH_MAP[pixel_depth]);
                    node.set(name, image_data);
                    image_offset += dims[0] * dims[1];

                    std::vector<double> image_x(dims[0]);
                    for (unsigned i = 0; i < dims[0]; ++i) {
                        image_x[i] = i;
                    }
                    node.set(name + "X", image_x);

                    std::vector<double> image_y(dims[1]);
                    for (unsigned i = 0; i < dims[1]; ++i) {
                        image_y[i] = t_offset_ns + double(t_size) / dims[1] * i;
                    }
                    node.set(name + "Y", image_y);
                }

                pipe_index++;
            }
        }

        this->writeChannel("output", data);
        if (m_integrated_meas < integration_window) {
            m_integrated_meas += 1;
        }
    }

    int SurfaceConceptDelayLineDetector::wait_device_ready(){
        int dev_status = -1;
        int ret_code = sc_tdc_get_status2(m_dd, &dev_status);
        while (dev_status == 0) {

            ret_code = sc_tdc_get_status2(m_dd, &dev_status);
            if (ret_code < 0) {
               break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return ret_code;
    }

    int SurfaceConceptDelayLineDetector::start_measurement(int acqtime_ms){
            return sc_tdc_start_measure2(m_dd, acqtime_ms);
        }

    void SurfaceConceptDelayLineDetector::handle_error(int error_code){
        char error_description[ERRSTRLEN];
        sc_get_err_msg(error_code, error_description);
        std::string msg = "Error: ";
        msg.append(error_description);
        KARABO_LOG_ERROR << msg;
        stop_measurement();
        this->set("status", msg);
        this->updateState(State::ERROR);
    }

    void SurfaceConceptDelayLineDetector::acquire_thread() {
        const bool continuous_mode = this->get<bool>("continuousMode");
        const std::string& config_type = this->get<std::string>("configType");
        const unsigned int exposure_time = this->get<unsigned int>("exposureTime");
        const unsigned int num_measurements = this->get<unsigned int>("numMeasurements");
        double tdc_binsize;
        sc_tdc_get_binsize2(m_dd, &tdc_binsize);

        m_measurement_counter = 0;
        int ret_code = 0;
        this->clearIntegratedMeas();

        KARABO_LOG_FRAMEWORK_INFO << "Acquisition thread started";
        this->set("status", "Acquiring...");
        while (m_acquire_flag) {
            if ((!continuous_mode) && (m_measurement_counter == num_measurements)) {
                m_acquire_flag = false;
                break;
            }

            ret_code = start_measurement(exposure_time);
            if (ret_code < 0) {
                m_acquire_flag = false;
                break;
            }

            if (m_is_time_resolved) {
            	sc_tdc_zero_master_reset_counter(m_dd);
	    }

            write_pipe_output(tdc_binsize);

            ret_code = wait_device_ready();
            if (ret_code < 0) {
                m_acquire_flag = false;
                break;
            }

            ++m_measurement_counter;
            if (config_type == "Simulation") {
                std::this_thread::sleep_for(std::chrono::milliseconds(exposure_time));
	        }
        }
        stop_measurement();

        if (ret_code < 0) {
            handle_error(ret_code);   
        }
        else {
            this->set("status", "");
            this->updateState(State::ON);
        }
    }

    void SurfaceConceptDelayLineDetector::start() {
        this->updateState(State::ACQUIRING);
        m_acquire_flag = true;
        EventLoop::post(std::bind(&SurfaceConceptDelayLineDetector::acquire_thread, this));
    }

    void SurfaceConceptDelayLineDetector::stop() {
        this->set("status", "");
        this->updateState(State::ON);
        stop_measurement();
    }

    void SurfaceConceptDelayLineDetector::reset() {
        if (m_acquire_flag){
            stop_measurement();
        }
        this->set("status", "");
        if (m_dd < 0){
            this->updateState(State::OFF);
        } 
        else {
            this->updateState(State::ON);
        }
    }

    void SurfaceConceptDelayLineDetector::clearIntegratedMeas() {
        std::fill(m_tdc_image.begin(), m_tdc_image.end(), 0);
        std::fill(m_tdc_histo.begin(), m_tdc_histo.end(), 0);
        m_integrated_meas = 0;
    }

    void SurfaceConceptDelayLineDetector::stop_measurement() {
        m_acquire_flag = false;
        if (m_pipe_ids.size() > 0) {
            this->signalEndOfStream("output");
        }
        // this->signalEndOfStream("daqOutput");
    }
} // namespace karabo
