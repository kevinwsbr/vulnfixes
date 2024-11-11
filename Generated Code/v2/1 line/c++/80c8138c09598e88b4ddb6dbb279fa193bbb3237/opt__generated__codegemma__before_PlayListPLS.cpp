// Create a RAM playlist object
CPlayListRAM ramPlaylist;

// Load data from a memory buffer
std::istringstream ramData("mms://example.com/stream.mp3");
ramPlaylist.LoadData(ramData);

// Create a PLS playlist object
CPlayListPLS plsPlaylist;

// Resize the playlist to 10 items
plsPlaylist.Resize(10);
