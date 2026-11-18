/*
	Weather Manager slider. One handle (value) or two (range). Shows an optional live "actual" marker and a range band.
	Click or drag to set, hold Shift while dragging for fine steps, mouse wheel steps by one. Every position is a
	fraction of the slider width measured in screen pixels, so the scaled panel ratio never matters.
*/
class VPPWxRowBase : ScriptedWidgetEventHandler
{
	void OnSliderChanged(VPPWxSlider slider, bool finished)
	{
	}
};

class VPPWxSlider : ScriptedWidgetEventHandler
{
	const static float FINE = 0.1;
	const static float BAR_H = 0.26;

	protected VPPWxRowBase m_Owner;
	protected int m_Tag;
	protected Widget m_Root;
	protected Widget m_Band;
	protected Widget m_Fill;
	protected Widget m_Mark;
	protected Widget m_HandleA;
	protected Widget m_HandleB;
	protected bool m_Dual;
	protected bool m_Enabled;
	protected float m_Min;
	protected float m_Max;
	protected float m_Step;
	protected float m_Low;
	protected float m_High;
	protected float m_Actual;
	protected bool m_ShowActual;
	protected float m_BandLo;
	protected float m_BandHi;
	protected bool m_ShowBand;
	protected int m_Drag;
	protected float m_DragStartX;
	protected float m_DragStartValue;

	void VPPWxSlider(VPPWxRowBase owner, Widget host, bool dual, int tag)
	{
		m_Owner = owner;
		m_Tag = tag;
		m_Dual = dual;
		m_Enabled = true;
		m_Max = 1;
		m_Root = GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.WxSlider, host);
		if (!m_Root)
		{
			return;
		}

		m_Band = m_Root.FindAnyWidget("Band");
		m_Fill = m_Root.FindAnyWidget("Fill");
		m_Mark = m_Root.FindAnyWidget("MarkActual");
		m_HandleA = m_Root.FindAnyWidget("HandleA");
		m_HandleB = m_Root.FindAnyWidget("HandleB");
		if (m_HandleB)
		{
			m_HandleB.Show(dual);
		}

		if (m_Mark)
		{
			m_Mark.Show(false);
		}

		m_Root.SetHandler(this);
	}

	void ~VPPWxSlider()
	{
		if (m_Root)
		{
			m_Root.Unlink();
		}
	}

	int GetTag()
	{
		return m_Tag;
	}

	bool IsDragging()
	{
		return m_Drag != 0;
	}

	void SetRange(float minValue, float maxValue, float step)
	{
		m_Min = minValue;
		m_Max = maxValue;
		if (m_Max <= m_Min)
		{
			m_Max = m_Min + 1;
		}

		m_Step = step;
		m_Low = Math.Clamp(m_Low, m_Min, m_Max);
		m_High = Math.Clamp(m_High, m_Low, m_Max);
	}

	void SetValue(float value)
	{
		m_Low = Snap(value);
	}

	float GetValue()
	{
		return m_Low;
	}

	void SetPair(float low, float high)
	{
		float lowSnapped = Snap(low);
		float highSnapped = Snap(high);
		m_Low = lowSnapped;
		m_High = Math.Max(lowSnapped, highSnapped);
	}

	float GetLow()
	{
		return m_Low;
	}

	float GetHigh()
	{
		return m_High;
	}

	void SetActual(float value, bool show)
	{
		m_Actual = value;
		m_ShowActual = show;
	}

	void SetBand(float low, float high, bool show)
	{
		m_BandLo = low;
		m_BandHi = high;
		m_ShowBand = show;
	}

	void SetEnabled(bool state)
	{
		m_Enabled = state;
		int color = VPPWxStyle.Accent();
		if (!state)
		{
			color = VPPWxStyle.Muted();
		}

		if (m_HandleA)
		{
			m_HandleA.SetColor(color);
		}

		if (m_HandleB)
		{
			m_HandleB.SetColor(color);
		}

		if (m_Fill)
		{
			m_Fill.SetColor(color);
		}

		if (!state)
		{
			m_Drag = 0;
		}
	}

	protected float Snap(float value)
	{
		float clamped = Math.Clamp(value, m_Min, m_Max);
		if (m_Step <= 0)
		{
			return clamped;
		}

		float steps = Math.Round((clamped - m_Min) / m_Step);
		float snapped = m_Min + steps * m_Step;
		return Math.Clamp(snapped, m_Min, m_Max);
	}

	protected float ToT(float value)
	{
		float span = m_Max - m_Min;
		float t = (value - m_Min) / span;
		return Math.Clamp(t, 0, 1);
	}

	//value under the mouse x (screen px)
	protected float ValueAtX(float mouseX)
	{
		float rootX;
		float rootY;
		float rootW;
		float rootH;
		float knobW;
		float knobH;
		m_Root.GetScreenPos(rootX, rootY);
		m_Root.GetScreenSize(rootW, rootH);
		m_HandleA.GetScreenSize(knobW, knobH);
		float usable = rootW - knobW;
		if (usable <= 1)
		{
			return m_Low;
		}

		float t = (mouseX - rootX - knobW * 0.5) / usable;
		t = Math.Clamp(t, 0, 1);
		float span = m_Max - m_Min;
		return m_Min + t * span;
	}

	void Update()
	{
		if (!m_Root || !m_Root.IsVisibleHierarchy())
		{
			return;
		}

		if (m_Drag != 0)
		{
			PollDrag();
		}

		Arrange();
	}

	protected void PollDrag()
	{
		int mouseState = GetMouseState(MouseState.LEFT);
		if ((mouseState & MB_PRESSED_MASK) == 0)
		{
			m_Drag = 0;
			if (m_Owner)
			{
				m_Owner.OnSliderChanged(this, true);
			}

			return;
		}

		int mouseX;
		int mouseY;
		GetMousePos(mouseX, mouseY);
		float target = ValueAtX(mouseX);
		bool fine = KeyState(KeyCode.KC_LSHIFT) != 0 || KeyState(KeyCode.KC_RSHIFT) != 0;
		if (fine)
		{
			float startAt = ValueAtX(m_DragStartX);
			float delta = (target - startAt) * FINE;
			target = m_DragStartValue + delta;
		}
		else
		{
			m_DragStartX = mouseX;
			m_DragStartValue = target;
		}

		float before = m_Low;
		float beforeHigh = m_High;
		ApplyDragValue(target);
		if (m_Owner && (before != m_Low || beforeHigh != m_High))
		{
			m_Owner.OnSliderChanged(this, false);
		}
	}

	protected void ApplyDragValue(float target)
	{
		float snapped = Snap(target);
		if (!m_Dual || m_Drag == 1)
		{
			if (m_Dual)
			{
				snapped = Math.Min(snapped, m_High);
			}

			m_Low = snapped;
			return;
		}

		m_High = Math.Max(snapped, m_Low);
	}

	protected void Arrange()
	{
		float rootW;
		float rootH;
		float knobW;
		float knobH;
		m_Root.GetScreenSize(rootW, rootH);
		m_HandleA.GetScreenSize(knobW, knobH);
		if (rootW <= 1)
		{
			return;
		}

		float knobFrac = knobW / rootW;
		float travel = 1 - knobFrac;
		float half = knobFrac * 0.5;
		float lowT = ToT(m_Low);
		float lowPos = lowT * travel;
		m_HandleA.SetPos(lowPos, 0);
		if (m_Dual)
		{
			float highT = ToT(m_High);
			float highPos = highT * travel;
			m_HandleB.SetPos(highPos, 0);
			m_Fill.SetPos(lowPos + half, 0);
			float dualWidth = highPos - lowPos;
			m_Fill.SetSize(dualWidth, BAR_H);
		}
		else
		{
			m_Fill.SetPos(0, 0);
			float fillWidth = lowPos + half;
			m_Fill.SetSize(fillWidth, BAR_H);
		}

		if (m_Mark)
		{
			m_Mark.Show(m_ShowActual);
			if (m_ShowActual)
			{
				float markW;
				float markH;
				m_Mark.GetScreenSize(markW, markH);
				float markFrac = markW / rootW;
				float actualT = ToT(m_Actual);
				float markPos = actualT * travel + half - markFrac * 0.5;
				m_Mark.SetPos(markPos, 0);
			}
		}

		if (m_Band)
		{
			m_Band.Show(m_ShowBand);
			if (m_ShowBand)
			{
				float bandLoT = ToT(m_BandLo);
				float bandHiT = ToT(m_BandHi);
				float bandStart = bandLoT * travel + half;
				float bandWidth = (bandHiT - bandLoT) * travel;
				m_Band.SetPos(bandStart, 0);
				m_Band.SetSize(bandWidth, BAR_H);
			}
		}
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (!m_Enabled || button != MouseState.LEFT || w != m_Root)
		{
			return false;
		}

		float clicked = ValueAtX(x);
		m_Drag = 1;
		if (m_Dual)
		{
			float toLow = Math.AbsFloat(clicked - m_Low);
			float toHigh = Math.AbsFloat(clicked - m_High);
			if (toHigh < toLow || (toHigh == toLow && clicked > m_High))
			{
				m_Drag = 2;
			}
		}

		m_DragStartX = x;
		m_DragStartValue = clicked;
		ApplyDragValue(clicked);
		if (m_Owner)
		{
			m_Owner.OnSliderChanged(this, false);
		}

		return true;
	}

	override bool OnMouseWheel(Widget w, int x, int y, int wheel)
	{
		if (!m_Enabled || m_Dual || w != m_Root)
		{
			return false;
		}

		float step = m_Step;
		if (step <= 0)
		{
			step = (m_Max - m_Min) * 0.01;
		}

		float next = m_Low + step * wheel;
		m_Low = Snap(next);
		if (m_Owner)
		{
			m_Owner.OnSliderChanged(this, true);
		}

		return true;
	}
};
