/* Copyright © 2026 WNKL Team */
#include "snap_tap.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/shared/config.h>
#include <engine/serverbrowser.h>

#include <game/client/gameclient.h>

void CSnapTap::OnReset()
{
	for(int d = 0; d < NUM_DUMMIES; d++)
		Reset(d);
}

void CSnapTap::Reset(int Dummy)
{
	m_aAppliedDirection[Dummy] = 0;
	m_aLastPressedDirection[Dummy] = 0;
	m_aLastPressedTime[Dummy] = 0;
	m_aPrevLeft[Dummy] = 0;
	m_aPrevRight[Dummy] = 0;
}

bool CSnapTap::IsActive() const
{
	return g_Config.m_WnklSnapTap != 0 && !IsBlockedByCommunity();
}

void CSnapTap::UpdateState(int Dummy, bool LeftPressed, bool RightPressed)
{
	const int64_t Now = time_get();
	if(LeftPressed && !m_aPrevLeft[Dummy])
	{
		m_aLastPressedDirection[Dummy] = -1;
		m_aLastPressedTime[Dummy] = Now;
	}
	if(RightPressed && !m_aPrevRight[Dummy])
	{
		m_aLastPressedDirection[Dummy] = 1;
		m_aLastPressedTime[Dummy] = Now;
	}

	m_aPrevLeft[Dummy] = LeftPressed ? 1 : 0;
	m_aPrevRight[Dummy] = RightPressed ? 1 : 0;
}

int CSnapTap::ResolveMovementDirection(int Dummy, bool LeftPressed, bool RightPressed, bool ShouldUpdateState)
{
	if(ShouldUpdateState)
		UpdateState(Dummy, LeftPressed, RightPressed);

	return ResolveDirection(Dummy, LeftPressed, RightPressed);
}

int CSnapTap::ResolveDirection(int Dummy, bool LeftPressed, bool RightPressed)
{
	if(LeftPressed == RightPressed)
	{
		if(!LeftPressed)
		{
			m_aAppliedDirection[Dummy] = 0;
			return 0;
		}

		if(!IsActive())
			return 0;

		int CandidateDirection = m_aLastPressedDirection[Dummy];
		if(CandidateDirection != -1 && CandidateDirection != 1)
			CandidateDirection = m_aAppliedDirection[Dummy] != 0 ? m_aAppliedDirection[Dummy] : -1;

		if(m_aAppliedDirection[Dummy] == 0)
		{
			m_aAppliedDirection[Dummy] = CandidateDirection;
		}
		else if(m_aAppliedDirection[Dummy] != CandidateDirection)
		{
			const int64_t Delay = (time_freq() * (int64_t)g_Config.m_WnklSnapTapDelay) / 1000;
			if(time_get() - m_aLastPressedTime[Dummy] >= Delay)
				m_aAppliedDirection[Dummy] = CandidateDirection;
		}

		return m_aAppliedDirection[Dummy];
	}

	m_aAppliedDirection[Dummy] = LeftPressed ? -1 : 1;
	return m_aAppliedDirection[Dummy];
}

bool CSnapTap::IsBlockedByCommunity() const
{
	return false;
}
