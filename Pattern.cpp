#include "Pattern.h"

namespace {

const char kFormatVersion = '2';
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
	if (iText[0] != kFormatVersion || iLength < 2 || !IsBars(DigitValue(iText[1]))) {
		return false;
	}
	oInfo.fBars = DigitValue(iText[1]);
	oInfo.fFirstNoteAt = 2;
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
}

void CPattern::Clear() {
	fNoteCount = 0;
	fTextLength = 0;
	fText[0] = 0;
}

void CPattern::Load(const char iText[], int iLength) {
	Clear();
	TTextInfo info;
	if (!ReadInfo(iText, iLength, info)) {
		return;
	}
	fBars = info.fBars;
	for (int at = info.fFirstNoteAt; at + kNoteTextLength <= iLength; at += kNoteTextLength) {
		TRecordedNote note;
		if (DecodeNote(iText + at, info.fVersion, note)) {
			Add(note);
		}
	}
}

bool CPattern::Add(const TRecordedNote& iNote) {
	if (IsFull() || iNote.fStart < 0 || iNote.fStart > kMaxPosition || iNote.fLength <= 0 ||
		iNote.fLength > kMaxPosition || iNote.fNoteNumber > 127 || iNote.fVelocity == 0 || iNote.fVelocity > 127) {
		return false;
	}
	fNotes[fNoteCount] = iNote;
	++fNoteCount;
	if (fTextLength == 0) {
		fText[0] = kFormatVersion;
		fText[1] = kDigits[fBars];
		fTextLength = 2;
	}
	EncodeNote(iNote, fText + fTextLength);
	fTextLength += kNoteTextLength;
	fText[fTextLength] = 0;
	return true;
}

void CPattern::Quantise(TJBox_Int32 iGrid, TJBox_Int32 iLength) {
	if (iGrid <= 0 || iLength <= 0) {
		return;
	}
	int count = 0;
	for (int i = 0; i < fNoteCount; ++i) {
		TRecordedNote note = fNotes[i];
		if (note.fStart < iLength) {
			TJBox_Int32 start = (note.fStart + iGrid / 2) / iGrid * iGrid;
			if (start >= iLength) {
				start = 0;
			}
			note.fStart = start;
			if (note.fLength > iLength - start) {
				note.fLength = iLength - start;
			}
		}
		// A note of the same pitch that starts at the same place already
		// takes this one in.
		bool merged = false;
		for (int j = 0; j < count && !merged; ++j) {
			TRecordedNote& other = fNotes[j];
			if (other.fNoteNumber == note.fNoteNumber && other.fStart == note.fStart) {
				if (note.fVelocity > other.fVelocity) {
					other.fVelocity = note.fVelocity;
				}
				if (note.fLength > other.fLength) {
					other.fLength = note.fLength;
				}
				merged = true;
			}
		}
		if (!merged) {
			fNotes[count] = note;
			++count;
		}
	}
	fNoteCount = count;
	Encode();
}

void CPattern::Encode() {
	if (fNoteCount == 0) {
		fTextLength = 0;
		fText[0] = 0;
		return;
	}
	fText[0] = kFormatVersion;
	fText[1] = kDigits[fBars];
	fTextLength = 2;
	for (int i = 0; i < fNoteCount; ++i) {
		EncodeNote(fNotes[i], fText + fTextLength);
		fTextLength += kNoteTextLength;
	}
	fText[fTextLength] = 0;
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
