 The provided code snippets are part of a function implementation in the context of a media processing library, likely related to handling ASF (Advanced Systems Format) demuxing. Let's go through these functions step-by-step and understand their purpose and functionality:

### Function 1: `gst_asf_demux_query`
This function handles queries related to seeking, latency, and segment information for a media stream being processed by the ASF demuxer. Here's what it does:

- **Switch Case on Query Type**: It starts with a switch case that determines the type of query (`GST_QUERY_SEEKING`, `GST_QUERY_LATENCY`, or `GST_QUERY_SEGMENT`).
  
  - For **`GST_QUERY_SEEKING`**: It checks if seeking is supported and sets the seekable state along with duration. If not, it logs a message indicating only support for time format seeking.
  
  - For **`GST_QUERY_LATENCY`**: It calculates latency based on whether the pipeline is live or not, adjusting the minimum and maximum latencies accordingly.
  
  - For **`GST_QUERY_SEGMENT`**: It extracts segment information from the demuxer's internal state (segment) and sets this in the query response.

- **Default Case**: If the query type is unsupported, it passes the query to a default handler (`gst_pad_query_default`).

### Function 2: `gst_asf_demux_change_state`
This function handles state changes in the GST (GStreamer) element that performs ASF demuxing. It's responsible for initializing various internal structures and resetting or freeing resources when transitioning between states. Here's what it does:

- **Switch Case on State Transition**: When transitioning from `NULL` to `READY`, it initializes the segment, sets flags indicating a need for new segment information, and creates necessary internal components like an adapter and metadata structure.
  
  - For other transitions (like from `PAUSED` to `READY` or `READY` to `NULL`), it resets internal states and frees resources associated with them.

### General Observations:
- **State Management**: The functions handle state changes in the demuxer element, ensuring proper initialization and cleanup of internal structures when elements are created, started, paused, or stopped.
  
- **Query Handling**: They provide specific handling for queries related to seeking, latency, and segment information, which is crucial for applications that need to interact with media streams dynamically (e.g., seeking in a video player).

### Potential Improvements:
- **Code Comments**: Adding more comments could help future maintainers understand the purpose and logic behind various parts of the code.
  
- **Error Handling**: Enhancing error handling for cases where query types are unsupported or state transitions do not occur as expected could improve robustness.

These functions together form part of a larger system responsible for multimedia data processing, including extraction and manipulation of media metadata and control over playback properties like seeking and latency.