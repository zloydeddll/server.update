modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();
		ServerUpdate.Get().Start();
	}
};
