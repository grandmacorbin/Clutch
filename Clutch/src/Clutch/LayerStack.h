#include "ctpch.h"
#include "Layer.h"

namespace Clutch {

	using LayerIterator = std::vector<Layer*>::iterator;
	
	class CLUTCH_API LayerStack
	{
	public:
		LayerStack();
		~LayerStack();

		void PushLayer(Layer* layer);
		void PushOverlay(Layer* overlay);
		void PopLayer(Layer* layer);
		void PopOverlay(Layer* overlay);

		LayerIterator begin() { return m_Layers.begin(); }
		LayerIterator end() { return m_Layers.end(); }
	private:
		std::vector<Layer*> m_Layers;
		LayerIterator m_LayerInsert;
	};

}