class VPPDropDownMenu extends ScriptedWidgetEventHandler
{
	protected Widget				m_Root;
	protected ScrollWidget			m_Scroller;
	protected Widget				m_ContentContainer;
	protected ref array<Widget>		m_Content	= new array<Widget>;
	
	protected Widget				m_Button;
	protected string                   m_TextCache;
	protected int 					m_IndexCache;
	protected TextWidget			m_Text;
	protected ImageWidget			m_ImageExpand;
	protected ImageWidget			m_ImageCollapse;
	
	protected bool					m_IsExpanded;
	ref ScriptInvoker				m_OnSelectItem	= new ScriptInvoker();

	void VPPDropDownMenu( Widget root, string text = "" )
	{
		m_Root				= GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.dropdown_prefab, root );

		m_Scroller			= ScrollWidget.Cast( m_Root.FindAnyWidget( "dropdown_container" ) );
		m_ContentContainer		= m_Root.FindAnyWidget( "dropdown_content" );
		m_Text				= TextWidget.Cast( m_Root.FindAnyWidget( "dropdown_text" ) );
		SetText( text );
		
		m_Button			= m_Root.FindAnyWidget( "dropdown_selector_button" );
		m_ImageExpand		= ImageWidget.Cast( m_Root.FindAnyWidget( "expand_image" ) );
		m_ImageCollapse	= ImageWidget.Cast( m_Root.FindAnyWidget( "collapse_image" ) );
		
		m_Root.SetHandler( this );
		
		RefreshContent();
	}

	void RefreshContent()
	{
		Widget child = m_ContentContainer.GetChildren();
		while( child )
		{
			if( m_Content.Find( child ) == -1 )
			{
				m_Content.Insert( child );
			}
			child = child.GetSibling();
		}
		
		m_ContentContainer.Update();
		m_Root.Update();
	}
	
	int AddElement( string text, Widget content = null )
	{
		ButtonWidget element = ButtonWidget.Cast( GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.dropdown_element, m_ContentContainer ) );
		TextWidget displayText = TextWidget.Cast(element.FindAnyWidget("displayText"));
		displayText.SetText(text);
		
		if( content )
		{
			element.AddChild( content, false );
		}
		m_ContentContainer.Update();
		m_Root.Update();
		
		m_Content.Insert( element );
		return m_Content.Count() - 1;
	}
	
	//FUBAR fix (large dropdowns): adds many entries with one layout update at the end. AddElement updates the
	//container and root after every entry, which is fine for a few entries but repeats a full GridSpacer layout per
	//entry for long lists (the XML Editor scope list holds every TYPES file: 1077 on our server).
	void AddElements( array<string> texts )
	{
		for ( int i = 0; i < texts.Count(); i++ )
		{
			ButtonWidget element = ButtonWidget.Cast( GetGame().GetWorkspace().CreateWidgets(VPPATUIConstants.dropdown_element, m_ContentContainer ) );
			TextWidget displayText = TextWidget.Cast(element.FindAnyWidget("displayText"));
			displayText.SetText(texts[i]);
			m_Content.Insert( element );
		}

		m_ContentContainer.Update();
		m_Root.Update();
	}

	void RemoveElement( int index )
	{
		if( 0 < index && index < m_Content.Count() )
		{
			delete m_Content.Get( index );
			m_ContentContainer.Update();
			m_Root.Update();
		}
	}

	void RemoveAllElements()
	{
	    //FUBAR fix (large dropdowns): one layout update after all deletes instead of one per deleted entry
	    for (int i = 0; i < m_Content.Count(); ++i)
	    {
	    		delete m_Content.Get( i );
	    }
	    m_ContentContainer.Update();
	    m_Root.Update();
	    m_Content	= new array<Widget>;
	}
	
	void Close()
	{
		if( m_IsExpanded )
		{
			m_IsExpanded = false;
			m_Scroller.Show( false );
			m_ImageExpand.Show( true );
			m_ImageCollapse.Show( false );
		}
	}
	
	void SetText( string text ){
		m_Text.SetText( text );
		m_TextCache = text;
	}

	string GetText(){
		return m_TextCache;
	}

	void SetIndex(int index){
		m_IndexCache = index;
	}

	int GetIndex(){
		return m_IndexCache;
	}
	
	override bool OnClick( Widget w, int x, int y, int button )
	{
		if( w == m_Button && button == MouseState.LEFT )
		{
			Toggle();
			return true;
		}
		
		int index = m_Content.Find( w );
		if( index > -1 )
		{
			m_OnSelectItem.Invoke( index );
			m_IsExpanded = false;
			m_Scroller.Show( m_IsExpanded );
			m_ImageExpand.Show( !m_IsExpanded );
			m_ImageCollapse.Show( m_IsExpanded );
			return true;
		}
		return false;
	}
	
	void Toggle()
	{
		m_IsExpanded = !m_IsExpanded;
		m_Scroller.Show( m_IsExpanded );
		m_ImageExpand.Show( !m_IsExpanded );
		m_ImageCollapse.Show( m_IsExpanded );
		
		m_Root.Update();
	}
	
	//fallback: clicks that land on the selector panel itself
	override bool OnMouseButtonUp( Widget w, int x, int y, int button )
	{
		if( w == m_Root && button == MouseState.LEFT )
		{
			Toggle();
			return true;
		}
		return false;
	}
}