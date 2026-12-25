#ifndef _SIMPLE_STATE_MACHINE_H_
#define _SIMPLE_STATE_MACHINE_H_

template < typename T >
class SimpleState
{
public:
	SimpleState( void )
	{
		m_parent = NULL;
	}

	virtual ~SimpleState() { }

	virtual void OnEnter( T userData ) { }
	virtual void OnUpdate( T userData ) { }
	virtual void OnExit( T userData ) { }
	virtual const char *GetName( void ) const = 0;

	void SetParent( SimpleState<T> *parent )	{ m_parent = parent; }
	SimpleState<T> *GetParent( void ) const		{ return m_parent; }

private:
	SimpleState<T> *m_parent;
};

template < typename T, typename S >
class SimpleStateMachine
{
public:
	SimpleStateMachine( void )
	{
		m_state = NULL;
	}

	void Reset( T userData )
	{
		m_userData = userData;
		m_state = NULL;
	}

	void SetState( S *newState )
	{
		if (m_state)
			m_state->OnExit( m_userData );

		newState->OnEnter( m_userData );

		m_state = newState;
		m_stateTimer.Start();
	}

	float GetStateDuration( void ) const	{ return m_stateTimer.GetElapsedTime(); }

	bool IsState( const S *state ) const	{ return (state == m_state); }

	void Update( void )
	{
		if (m_state)
			m_state->OnUpdate( m_userData );
	}

protected:
	S *m_state;
	IntervalTimer m_stateTimer;
	T m_userData;
};


#endif

