#include "Pattern.h"

namespace {

const char kFormatVersion = '3';
const char kUnquantisedFormatVersion = '2';
const char kOldFormatVersion = '1';

const char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

// The value of one character of a note, or -1 if it is none of kDigits.
int DigitValue(char iCharacter) {
	if (iCharacter >= 'A' && iCharacter <= 'Z') {
		return iCharacter - 'A';
	}
	if (iCharacter >= 'a' && iCharacter <= 'z') {
		return iCharacter - 'a' + 26;
	}
	if (iCharacter >= '0' && iCharacter <= '9') {
		return iCharacter - '0' + 52;
	}
	if (iCharacter == '-') {
		return 62;
	}
	if (iCharacter == '_') {
		return 63;
	}
	return -1;
}

void EncodeNote(const TRecordedNote& iNote, char oText[]) {
	const TJBox_UInt64 bits =
		(static_cast<TJBox_UInt64>(iNote.fStart) << 37) |
		(static_cast<TJBox_UInt64>(iNote.fLength) << 14) |
		(static_cast<TJBox_UInt64>(iNote.fNoteNumber) << 7) |
		static_cast<TJBox_UInt64>(iNote.fVelocity);
	for (int i = 0; i < CPattern::kNoteTextLength; ++i) {
		oText[i] = kDigits[(bits >> (54 - 6 * i)) & 63];
	}
}

// A note of version iVersion: 23 bits for start and length, 22 in version 1.
bool DecodeNote(const char iText[], char iVersion, TRecordedNote& oNote) {
	TJBox_UInt64 bits = 0;
	for (int i = 0; i < CPattern::kNoteTextLength; ++i) {
		const int digit = DigitValue(iText[i]);
		if (digit < 0) {
			return false;
		}
		bits = (bits << 6) | static_cast<TJBox_UInt64>(digit);
	}
	const int positionBits = iVersion == kOldFormatVersion ? 22 : 23;
	const TJBox_UInt64 mask = (static_cast<TJBox_UInt64>(1) << positionBits) - 1;
	oNote.fStart = static_cast<TJBox_Int32>((bits >> (14 + positionBits)) & mask);
	oNote.fLength = static_cast<TJBox_Int32>((bits >> 14) & mask);
	oNote.fNoteNumber = static_cast<TJBox_UInt8>((bits >> 7) & 127);
	oNote.fVelocity = static_cast<TJBox_UInt8>(bits & 127);
	return oNote.fLength > 0 && oNote.fVelocity > 0;
}

} // namespace

bool CPattern::IsBars(int iBars) {
	return iBars == 1 || iBars == 2 || iBars == 4 || iBars == 8 || iBars == 16;
}

bool CPattern::ReadInfo(const char iText[], int iLength, TTextInfo& oInfo) {
	if (iLength <= 0) {
		return false;
	}
	oInfo.fVersion = iText[0];
	if (iText[0] == kOldFormatVersion) {
		oInfo.fBars = kDefaultBars;
		oInfo.fFirstNoteAt = 1;
		return true;
	}
	if ((iText[0] != kFormatVersion && iText[0] != kUnquantisedFormatVersion) || iLength < 2 || !IsBars(DigitValue(iText[1]))) {
		return false;
	}
	oInfo.fBars = DigitValue(iText[1]);
	oInfo.fQuantisation = TQuantisation();
	oInfo.fFirstNoteAt = 2;
	if (iText[0] == kFormatVersion) {
		if (iLength < kHeaderLength) {
			return false;
		}
		const int grid = DigitValue(iText[2]);
		const int shuffle = DigitValue(iText[3]);
		if (grid < 0 || grid > 12 || shuffle < 0 || shuffle >= TQuantisation::kShuffleCount) {
			return false;
		}
		if (grid > 0) {
			oInfo.fQuantisation.fGrid = grid > 6 ? grid - 6 : grid;
			oInfo.fQuantisation.fTriplets = grid > 6;
			oInfo.fQuantisation.fShuffle = shuffle;
		}
		oInfo.fFirstNoteAt = kHeaderLength;
	}
	return true;
}

bool CPattern::ReadNote(const char iText[], const TTextInfo& iInfo, TRecordedNote& oNote) {
	return DecodeNote(iText, iInfo.fVersion, oNote);
}

void CPattern::SetBars(int iBars) {
	if (!IsBars(iBars) || iBars == fBars) {
		return;
	}
	fBars = iBars;
	Encode();
	UpdatePlayed();
}

void CPattern::Clear() {
	if (fTakeFrom >= 0) {
		fTakeFrom = 0;
	}
	fNoteCount = 0;
	fTextLength = 0;
	fText[0] = 0;
	fQuantisation = TQuantisation();
	fPlayedCount = 0;
}

void CPattern::SetQuantisation(const TQuantisation& iQuantisation) {
	if (iQuantisation == fQuantisation) {
		return;
	}
	fQuantisation = iQuantisation.IsOn() ? iQuantisation : TQuantisation();
	Encode();
	UpdatePlayed();
}

void CPattern::SetBarLength(TJBox_Int32 iBarLength) {
	if (iBarLength <= 0 || iBarLength == fBarLength) {
		return;
	}
	fBarLength = iBarLength;
	UpdatePlayed();
}

TRecordedNote CPattern::PlayedNote(const TRecordedNote& iNote, const TQuantisation& iQuantisation, TJBox_Int32 iLength, TJBox_Int32 iBarLength) {
	TRecordedNote note = iNote;
	if (!iQuantisation.IsOn() || note.fStart >= iLength) {
		return note;
	}
	note.fStart = static_cast<TJBox_Int32>(iQuantisation.Start(note.fStart, iLength, iBarLength));
	if (note.fLength > iLength - note.fStart) {
		note.fLength = iLength - note.fStart;
	}
	return note;
}

int CPattern::MovedInto(int iFirst, TJBox_Int32 iFrom, TJBox_Int32 iTo, TRecordedNote oNotes[]) const {
	int count = 0;
	for (int i = iFirst < 0 ? 0 : iFirst; i < fNoteCount; ++i) {
		const TRecordedNote& recorded = fNotes[i];
		if (recorded.fStart >= iFrom && recorded.fStart < iTo) {
			continue;
		}
		const TRecordedNote note = PlayedNote(recorded, fQuantisation, Length(), fBarLength);
		if (note.fStart < iFrom || note.fStart >= iTo) {
			continue;
		}
		bool merged = false;
		for (int j = 0; j < count; ++j) {
			TRecordedNote& other = oNotes[j];
			if (other.fNoteNumber == note.fNoteNumber && other.fStart == note.fStart) {
				if (note.fVelocity > other.fVelocity) {
					other.fVelocity = note.fVelocity;
				}
				if (note.fLength > other.fLength) {
					other.fLength = note.fLength;
				}
				merged = true;
				break;
			}
		}
		if (!merged) {
			oNotes[count++] = note;
		}
	}
	return count;
}

void CPattern::UpdatePlayed() {
	fPlayedCount = 0;
	for (int i = 0; i < fNoteCount; ++i) {
		AddPlayed(fNotes[i], fTakeFrom >= 0 && i >= fTakeFrom);
	}
}

void CPattern::AddPlayed(const TRecordedNote& iNote, bool iAsPlayed) {
	const TQuantisation quantisation = iAsPlayed ? TQuantisation() : fQuantisation;
	const TRecordedNote note = PlayedNote(iNote, quantisation, Length(), fBarLength);
	// While quantised, a note of the same pitch that starts at the same place
	// already takes this one in.
	if (quantisation.IsOn()) {
		for (int i = 0; i < fPlayedCount; ++i) {
			TRecordedNote& other = fPlayed[i];
			if (other.fNoteNumber == note.fNoteNumber && other.fStart == note.fStart) {
				if (note.fVelocity > other.fVelocity) {
					other.fVelocity = note.fVelocity;
				}
				if (note.fLength > other.fLength) {
					other.fLength = note.fLength;
				}
				return;
			}
		}
	}
	fPlayed[fPlayedCount] = note;
	++fPlayedCount;
}

void CPattern::Load(const char iText[], int iLength) {
	// The loaded notes are none of the take's.
	const bool taking = fTakeFrom >= 0;
	fTakeFrom = -1;
	Clear();
	TTextInfo info;
	if (ReadInfo(iText, iLength, info)) {
		fBars = info.fBars;
		fQuantisation = info.fQuantisation;
		for (int at = info.fFirstNoteAt; at + kNoteTextLength <= iLength; at += kNoteTextLength) {
			TRecordedNote note;
			if (DecodeNote(iText + at, info.fVersion, note)) {
				Add(note);
			}
		}
	}
	if (taking) {
		fTakeFrom = fNoteCount;
	}
}

void CPattern::BeginTake() {
	fTakeFrom = fNoteCount;
}

int CPattern::EndTake() {
	const int from = fTakeFrom;
	fTakeFrom = -1;
	if (from >= 0 && from < fNoteCount) {
		UpdatePlayed();
	}
	return from;
}

bool CPattern::Add(const TRecordedNote& iNote) {
	if (IsFull() || iNote.fStart < 0 || iNote.fStart > kMaxPosition || iNote.fLength <= 0 ||
		iNote.fLength > kMaxPosition || iNote.fNoteNumber > 127 || iNote.fVelocity == 0 || iNote.fVelocity > 127) {
		return false;
	}
	fNotes[fNoteCount] = iNote;
	++fNoteCount;
	AddPlayed(iNote, fTakeFrom >= 0);
	if (fTextLength == 0) {
		EncodeHeader();
	}
	EncodeNote(iNote, fText + fTextLength);
	fTextLength += kNoteTextLength;
	fText[fTextLength] = 0;
	return true;
}

void CPattern::Encode() {
	if (fNoteCount == 0) {
		fTextLength = 0;
		fText[0] = 0;
		return;
	}
	EncodeHeader();
	for (int i = 0; i < fNoteCount; ++i) {
		EncodeNote(fNotes[i], fText + fTextLength);
		fTextLength += kNoteTextLength;
	}
	fText[fTextLength] = 0;
}

void CPattern::EncodeHeader() {
	const int grid = fQuantisation.IsOn() ? fQuantisation.fGrid + (fQuantisation.fTriplets ? 6 : 0) : 0;
	const int shuffle = fQuantisation.IsOn() ? fQuantisation.fShuffle : 0;
	fText[0] = kFormatVersion;
	fText[1] = kDigits[fBars];
	fText[2] = kDigits[grid];
	fText[3] = kDigits[shuffle];
	fTextLength = kHeaderLength;
}

bool CPattern::StartsWith(const char iText[], int iLength) const {
	if (iLength > fTextLength) {
		return false;
	}
	for (int i = 0; i < iLength; ++i) {
		if (iText[i] != fText[i]) {
			return false;
		}
	}
	return true;
}
