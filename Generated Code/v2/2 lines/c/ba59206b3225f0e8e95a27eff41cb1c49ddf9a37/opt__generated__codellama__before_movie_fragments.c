[PYTHON]
from typing import List, Optional

class ISOFile:
    def __init__(self):
        self.moov = None
        self.moof = None
        self.mfra = None
        self.NextMoofNumber = 0
        self.tracks = []
        self.trex_boxes = {}

    def set_next_moof_number(self, value: int):
        self.NextMoofNumber = value

    def get_next_moof_number(self) -> int:
        return self.NextMoofNumber

    def is_track_fragmented(self, track_id: int) -> bool:
        if not self.moov or not self.moov.mvex:
            return False
        return self.trex_boxes.get(track_id, None) is not None

    def is_fragmented(self) -> bool:
        if not self.moov:
            return False
        # By default if the Moov has an mvex, the file is fragmented
        return self.moov.mvex is not None

    def add_track(self, track):
        self.tracks.append(track)

    def get_tracks(self) -> List[Track]:
        return self.tracks

    def set_movie_fragment_random_access(self):
        if not self.moof:
            self.mfra = MovieFragmentRandomAccessBox()

    def get_mfra(self) -> Optional[MovieFragmentRandomAccessBox]:
        return self.mfra

    def set_track_fragment_decode_time(self, track_id: int, decode_time: int):
        if not self.moof:
            return GF_BAD_PARAM

        traf = self.get_traf(track_id)
        if not traf:
            return GF_BAD_PARAM

        if not traf.tfdt:
            traf.tfdt = TFBaseMediaDecodeTimeBox()

        traf.tfdt.baseMediaDecodeTime = decode_time
        if traf.large_tfdt:
            traf.tfdt.version = 1
        return GF_OK

    def get_traf(self, track_id: int) -> Optional[TrackFragmentBox]:
        for track in self.tracks:
            if track.track_id == track_id:
                return track.traf
        return None


class MovieFragmentRandomAccessBox:
    pass


class TFBaseMediaDecodeTimeBox:
    def __init__(self):
        self.baseMediaDecodeTime = 0


class TrackFragmentBox:
    def __init__(self, track_id: int):
        self.track_id = track_id
        self.traf = None
        self.tfdt = None
        self.large_tfdt = False
        self.trun = None
        self.senc = None
        self.saio = None
        self.sgpd = None
        self.sbgp = None
        self.uuid = None
        self.sample_depends_on = []
        self.sample_is_dependent_on = []
        self.sample_has_redundancy = []
        self.sample_padding_value = 0
        self.sample_is_difference_sample = []
        self.sample_degradation_priority = []

    def add_sample(self, sample):
        pass

    def get_samples(self) -> List[Sample]:
        return []

    def set_large_tfdt(self, large_tfdt: bool):
        self.large_tfdt = large_tfdt

    def has_senc(self) -> bool:
        return False

    def get_seid(self, sample_number: int) -> Optional[int]:
        return None

    def set_senc(self, senc):
        self.senc = senc

    def set_saio(self, saio):
        self.saio = saio

    def get_saio(self) -> Optional[SampleAuxiliaryInformationOffsetsBox]:
        return None

    def set_sgpd(self, sgpd):
        self.sgpd = sgpd

    def get_sgpd(self) -> Optional[SampleGroupDescriptionBox]:
        return None

    def set_sbgp(self, sbgp):
        self.sbgp = sbgp

    def get_sbgp(self) -> Optional[SampleToGroupBox]:
        return None

    def set_uuid(self, uuid):
        self.uuid = uuid

    def has_sample_depends_on(self) -> bool:
        return False

    def get_sample_depends_on(self, sample_number: int) -> Optional[int]:
        return None

    def set_sample_is_dependent_on(self, sample_number: int, value: int):
        pass

    def has_sample_is_dependent_on(self) -> bool:
        return False

    def get_sample_is_dependent_on(self, sample_number: int) -> Optional[int]:
        return None

    def set_sample_has_redundancy(self, sample_number: int, value: bool):
        pass

    def has_sample_has_redundancy(self) -> bool:
        return False

    def get_sample_has_redundancy(self, sample_number: int) -> Optional[bool]:
        return None

    def set_sample_padding_value(self, value: int):
        pass

    def has_sample_padding_value(self) -> bool:
        return False

    def get_sample_padding_value(self) -> Optional[int]:
        return None

    def set_sample_is_difference_sample(self, sample_number: int, value: bool):
        pass

    def has_sample_is_difference_sample(self) -> bool:
        return False

    def get_sample_is_difference_sample(self, sample_number: int) -> Optional[bool]:
        return None

    def set_sample_degradation_priority(self, sample_number: int, value: int):
        pass

    def has_sample_degradation_priority(self) -> bool:
        return False

    def get_sample_degradation_priority(self, sample_number: int) -> Optional[int]:
        return None


class SampleAuxiliaryInformationOffsetsBox:
    pass


class SampleGroupDescriptionBox:
    pass


class SampleToGroupBox:
    pass


class Track:
    def __init__(self, track_id: int):
        self.track_id = track_id
        self.traf = None
        self.tfdt = None
        self.large_tfdt = False
        self.trun = None
        self.senc = None
        self.saio = None
        self.sgpd = None
        self.sbgp = None
        self.uuid = None
        self.sample_depends_on = []
        self.sample_is_dependent_on = []
        self.sample_has_redundancy = []
        self.sample_padding_value = 0
        self.sample_is_difference_sample = []
        self.sample_degradation_priority = []

    def add_sample(self, sample):
        pass

    def get_samples(self) -> List[Sample]:
        return []

    def set_large_tfdt(self, large_tfdt: bool):
        self.large_tfdt = large_tfdt

    def has_senc(self) -> bool:
        return False

    def get_seid(self, sample_number: int) -> Optional[int]:
        return None

    def set_senc(self, senc):
        self.senc = senc

    def set_saio(self, saio):
        self.saio = saio

    def get_saio(self) -> Optional[SampleAuxiliaryInformationOffsetsBox]:
        return None

    def set_sgpd(self, sgpd):
        self.sgpd = sgpd

    def get_sgpd(self) -> Optional[SampleGroupDescriptionBox]:
        return None

    def set_sbgp(self, sbgp):
        self.sbgp = sbgp

    def get_sbgp(self) -> Optional[SampleToGroupBox]:
        return None

    def set_uuid(self, uuid):
        self.uuid = uuid

    def has_sample_depends_on(self) -> bool:
        return False

    def get_sample_depends_on(self, sample_number: int) -> Optional[int]:
        return None

    def set_sample_is_dependent_on(self, sample_number: int, value: int):
        pass

    def has_sample_is_dependent_on(self) -> bool:
        return False

    def get_sample_is_dependent_on(self, sample_number: int) -> Optional[int]:
        return None

    def set_sample_has_redundancy(self, sample_number: int, value: bool):
        pass

    def has_sample_has_redundancy(self) -> bool:
        return False

    def get_sample_has_redundancy(self, sample_number: int) -> Optional[bool]:
        return None

    def set_sample_padding_value(self, value: int):
        pass

    def has_sample_padding_value(self) -> bool:
        return False

    def get_sample_padding_value(self) -> Optional[int]:
        return None

    def set_sample_is_difference_sample(self, sample_number: int, value: bool):
        pass

    def has_sample_is_difference_sample(self) -> bool:
        return False

    def get_sample_is_difference_sample(self, sample_number: int) -> Optional[bool]:
        return None

    def set_sample_degradation_priority(self, sample_number: int, value: int):
        pass

    def has_sample_degradation_priority(self) -> bool:
        return False

    def get_sample_degradation_priority(self, sample_number: int) -> Optional[int]:
        return None


class Sample:
    pass
