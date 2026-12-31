#pragma once
namespace vicehome {
// The layout and the publisher must always use the same names. The
// conventional alias is also the default when a live link isn't available.
inline constexpr char artName[]="vice_air_now_playing_533";
inline constexpr const char* frameNames[]={
    "vice_air_strip_538_a","vice_air_strip_538_b","vice_air_strip_538_c"
};
inline constexpr char modelName[]="viceairhome5313";
inline constexpr char fieldName[]="frame";
// The hash natives add a child of ScriptDatastoreRoot. The layout's
// PATH_ABSOLUTE resolver starts one level higher than those natives.
// Keep the registered model stable so older style/transport settings carry over.
inline constexpr char fieldPath[]="ScriptDatastoreRoot.viceairhome5313.frame";
}
